#Import libraries
from torch.utils.data import DataLoader
from preprocess import FluidDataset
import torch.optim as optim
import torch.nn as nn
import torch

#Set device
device = "cuda" if torch.cuda.is_available() else "cpu"

#Create Model Class
class FluidModel(nn.Module):
    #Initialisation Function
    def __init__(self, in_channels, in_features, out_features):
        #Inheritance function
        super().__init__()

        #CNN Layer
        self.cnn_layer = nn.Sequential(
            nn.Conv3d(in_channels, 16, kernel_size=3, padding=1),
            nn.ReLU(),
            nn.MaxPool3d(2),
            nn.Conv3d(16, 32, kernel_size=3, padding=1),
            nn.ReLU(),
            nn.AdaptiveAvgPool3d((4, 4, 4)),
            nn.Flatten()
        )
        cnn_output_size = 32 * 4 * 4 * 4

        #Linear Layer
        self.linear_layer = nn.Sequential(
            nn.BatchNorm1d(in_features),
            nn.Linear(in_features, 64),
            nn.ReLU(),
            nn.BatchNorm1d(64)
        )

        #Final Layer
        self.final_layer = nn.Sequential(
            nn.Linear(cnn_output_size + 64, 128),
            nn.LeakyReLU(),
            nn.Dropout(0.15),
            nn.Linear(128, 64),
            nn.LeakyReLU(),
            nn.Dropout(0.15),
            nn.Linear(64, 32),
            nn.LeakyReLU(),
            nn.Dropout(0.15),
            nn.Linear(32, out_features)
        )

    #Forward Pass
    def forward(self, cnn_input, linear_input):
        #Get output for first 2 layers
        cnn_output = self.cnn_layer(cnn_input)
        linear_output = self.linear_layer(linear_input)

        #Create input for final layer from 2 previous outputs
        final_input = torch.cat((cnn_output, linear_output), dim=1)

        #Return output by passing input through final layer
        return self.final_layer(final_input)

#Create custom physics informed loss function
def physics_informed_loss(predictions, target, input, area):
    #Mean squared error
    loss = nn.MSELoss()
    mse = loss(predictions, target)

    #Loop through multistep output
    for i in range(20):
        #Initialise important variables for mass continuity and momentum conservation loss tracking
        density = input[:, 3]
        velocity = input[:, 2]
        viscosity = input[:, 5]
        dx = input[:, 1]
        dt = dx / velocity
        curr_pressure = predictions[:, i]
        init_pressure = predictions[:, i] if i == 0 else predictions[:, i - 1]
        curr_area = area[:, i]
        init_area = area[:, i] if i == 0 else area[:, i - 1]
        diameter = 2 * torch.sqrt(curr_area / torch.pi)
        curr_Q = curr_area * velocity
        init_Q = init_area *  velocity
        reynolds_no = (density * velocity * dx) / viscosity
        f = 64 / reynolds_no

        #Calculate and accumulate  mass continuity and momentum conservation losses
        if i == 0:
            curr_m = (((curr_pressure - init_pressure) / dt) + ((density * (velocity ** 2) * (curr_Q - init_Q)) / (curr_area * dx) )) ** 2
            curr_p = (((curr_Q - init_Q) / dt) + ((curr_area * (curr_pressure - init_pressure)) / (density * dx)) + ((f * curr_Q * curr_Q) / (2 * curr_area * diameter))) ** 2
        else:
            curr_m += (((curr_pressure - init_pressure) / dt) + ((density * (velocity ** 2) * (curr_Q - init_Q)) / (curr_area * dx) )) ** 2
            curr_p += (((curr_Q - init_Q) / dt) + ((curr_area * (curr_pressure - init_pressure)) / (density * dx)) + ((f * curr_Q * curr_Q) / (2 * curr_area * diameter))) ** 2

    #Evaluate physics informed losses
    mass_loss = curr_m.mean() / 20
    p_loss = curr_p.mean() / 20

    #Return total loss
    return mse + (mass_loss * 0.15) + (p_loss * 0.15)


if __name__ == "__main__":
    #Load data
    data = FluidDataset("Model/data/pipe_pressure_train.csv")
    dataload = DataLoader(data, batch_size=16, shuffle=True, drop_last=True)

    #Create model and important training variables
    model = FluidModel(data[0][0].shape[0], data[0][1].shape[0], data[0][2].shape[0]).to(device)
    epochs = 5000
    learning_rate = 0.001
    optimizer = optim.Adam(model.parameters(), learning_rate)
    scheduler = optim.lr_scheduler.StepLR(optimizer, step_size=2200)

    #Train model
    for _ in range(epochs):
        #Put model in training mode
        model.train()
        total_loss = 0

        for bin, x, y, area in dataload:
            #Forward pass
            y_pred = model(bin, x)

            #Calculate loss
            loss = physics_informed_loss(y_pred, y, x, area)

            #Zero out gradient
            optimizer.zero_grad()

            #Backward pass
            loss.backward()

            #Adjust weights
            optimizer.step()

            total_loss += loss.item()

        scheduler.step()

        if _ % 10 == 0: print(f"Epoch {_} | Loss: {total_loss / len(dataload)}")

    #Save model
    torch.save(model.state_dict(), "Model/models/FluidModel.pth")
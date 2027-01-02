#Import Libraries
from train import FluidModel, physics_informed_loss
from preprocess import FluidDataset
from torch.utils.data import DataLoader
import torch

#Set device
device = "cuda" if torch.cuda.is_available() else "cpu"

#Load Data
data = FluidDataset("Model/data/pipe_pressure_test.csv")
dataload = DataLoader(data, batch_size=10, shuffle=True, drop_last=True)

#Create model and load model weights
model = FluidModel(data[0].shape[0], data[1].shape[1], data[2].shape[1]).to(device)
model.load_state_dict(torch.load("Model/models/FluidModel.pth", map_location=device))

#Set model to eval and evaluate model performance
model.eval()
with torch.no_grad():
    total_loss = 0.0
    for bin, x, y, area in dataload:
        #Make prediction
        y_pred = model(bin, x)

        #Compute loss
        total_loss += physics_informed_loss(y_pred, y, x, area)

    #Print results
    print(f"Physics Informed Loss: {total_loss / len(dataload)}")

#Save traced model
dummy_bin = torch.ones((1, 1, 128, 64, 64), dtype=torch.float32).to(device=device)
dummy_params = torch.randn((1, 6), dtype=torch.float32).to(device=device)
traced_model = torch.jit.trace(model, (dummy_bin, dummy_params))
traced_model.save("Model/models/FluidModel.pt")
#Import libraries
from torch.utils.data import Dataset, DataLoader
from preprocess import FluidDataset
import torch.nn as nn
import pandas as pd
import numpy as np
import torch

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
            nn.MaxPool3d(3),
            nn.Conv3d(16, 32, kernel_size=3, padding=1),
            nn.ReLU(),
            nn.AdaptiveAvgPool3d((4, 4, 4)),
            nn.Flatten()
        )
        cnn_output_size = 32 * 4 * 4 * 4

        #Linear Layer
        self.linear_layer = nn.Sequential(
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

#Create custom loss function
def physics_informed_loss(predictions, target, input):
    return
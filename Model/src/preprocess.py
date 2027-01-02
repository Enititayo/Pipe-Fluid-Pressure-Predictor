#Import libraries
from torch.utils.data import Dataset
import pandas as pd
import numpy as np
import torch

#Dataset class
class FluidDataset(Dataset):
    #Initialisation function
    def __init__(self, file):
        #Load dataset and choose fastest device
        self.df = pd.read_csv(file)
        self.device = "cuda" if torch.cuda.is_available() else "cpu"

        #Create a list for the binary file
        self.bin_files = self.df["Geometry Name"].values
        self.file_header = "Model/data/Pipe Geometry/" 

        #Separate input from output
        self.input = torch.tensor(self.df[["Bulk Modulus", "dx", "Velocity", "Density", "Volume", "Viscosity"]].values, dtype=torch.float32, device=self.device)
        output = self.df.drop(columns=["Geometry Name", "dx", "Bulk Modulus", "Velocity", "Density", "Volume", "Viscosity"])

        self.target = torch.tensor(output.drop(columns=[f"A_{i}" for i in range(1, 21)]).values, dtype=torch.float32, device=self.device)
        self.area = torch.tensor(output.drop(columns=[f"P_{i}" for i in range(1, 21)]).values, dtype=torch.float32, device=self.device)

        #Prepare empty array for pipe geometry
        num_samples = len(self.df)
        grids = np.empty((num_samples, 1, 128, 64, 64), dtype=np.uint8)

        #Loop through all bin files and update grid in place
        for i, fname in enumerate(self.df["Geometry Name"].values):
            with open(self.file_header + fname, "rb") as f:
                x, y, z = np.fromfile(f, dtype=np.int32, count=3)
                grids[i, 0] = np.fromfile(f, dtype=np.uint8, count=x * y * z).reshape((x, y, z))

        #Convert to tensor
        self.bins = torch.from_numpy(grids).to(self.device, dtype=torch.float32)

    #Dataset length
    def __len__(self):
        return self.df.shape[0]

    #Get specific row in dataset
    def __getitem__(self, idx):
        #Return Binary, Input and Output Data
        return self.bins[idx], self.input[idx], self.target[idx], self.area[idx]
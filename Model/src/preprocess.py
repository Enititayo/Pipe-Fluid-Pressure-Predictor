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


    #Dataset length
    def __len__(self):
        return self.df.shape[0]

    #Get specific row in dataset
    def __getitem__(self, idx):
        #Get file directory
        file = self.file_header + self.bin_files[idx]

        #Open file
        with open(file, "rb") as f:
            #Get dimensions
            dims = np.fromfile(f, dtype=np.int32, count=3)
            if dims.size != 3:
                raise ValueError(f"Invalid header in {file}")
            x, y, z = int(dims[0]), int(dims[1]), int(dims[2])

            #Load the actual data
            expected = x * y * z
            raw_grid = np.fromfile(f, dtype=np.uint8, count=expected)
            if raw_grid.size != expected:
                raise ValueError(f"Expected {expected} cells, got {raw_grid.size} in {file}")

        #Reshape grid and turn to tensor
        raw_grid = raw_grid.reshape((x, y, z))
        bin_tensor = torch.tensor(raw_grid, dtype=torch.float32, device=self.device)
        if bin_tensor.ndim == 3:
            bin_tensor = bin_tensor.unsqueeze(0)

        #Return Binary, Input and Output Data
        return bin_tensor, self.input[idx], self.target[idx], self.area[idx]
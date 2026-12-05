//Include necessary libraries
module;
#include <iostream>
#include <vector>
#include <raylib.h>
#include <raymath.h>
import variables;

export module objects;

//Use namespace std for clean writing
using namespace std;

//Create Pipe Object
export class Pipe {
    public:
        Model pipeModel;
        Vector3 position;
        vector <vector<vector<float>>> pressure;
        vector <vector<vector<float>>> is_wall;
        vector <vector<vector<float>>> grid_label

        //Create Constructor
        Pipe (char* fileName, Vector3 pos){
            //Initialise important variables
            pipeModel = LoadModel(fileName);
            position = pos;
        }

        //Draw the Pipe
        void draw (){
            DrawModel(pipeModel, position, 1.0, RAYWHITE);
        }
};

//Create FluidSolver Object
export class FluidSolver {
    public:
        float ρ;
        float volume;
        float dT;
        Pipe& pipe;
        vector <vector<vector<Vector3>>> position;
        vector <vector<vector<Vector3>>> velocity_i;
        vector <vector<vector<Vector3>>> velocity_f;

        //Create constructor
        Fluid (float rho, float vol, Pipe& currPipe){
            //Initialise important variables
            ρ = rho;
            volume = vol;
            pipe = currPipe;
        }

        //Draw Fluid
        void draw (){
            //Loop through the 3 Levels of the list
            for (int i = 0; i < position.size(); i++){
                for (int a = 0; a < position[i].size(); a++){
                    for (int b = 0; b < position[i][a].size(); b++){
                        //Draw Each Grid
                        DrawCube(position[i][a][b], dz, dy, dx, SKYBLUE);
                    }
                }
            }
        }

        //Update fluid physics
        void fluid_physics (){}

        //Update fluid position
        void update (){
            //Loop through the 3 Levels of the list
            for (int i = 0; i < position.size(); i++){
                for (int a = 0; a < position[i].size(); a++){
                    for (int b = 0; b < position[i][a].size(); b++){
                        //Update Fluid Position
                        position[i][a][b] += Vector3Scale(velocity_f[i][a][b], dT);
                    }
                }
            }
        }
};
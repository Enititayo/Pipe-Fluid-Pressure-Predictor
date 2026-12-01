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

//Create Fluid Object
export class Fluid {
    public:
        float ρ;
        float volume;
        float dT;
        vector <vector<vector<Vector3>>> position;
        vector <vector<vector<Vector3>>> velocity;
        vector <vector<vector<Vector3>>> pressure;

        //Create constructor
        Fluid (float rho, float vol){
            //Initialise important variables
            ρ = rho;
            volume = vol;
        }

        //Draw Fluid
        void draw (){
            //Loop through the 3 Levels of the list
            for (int i = 0; i < position.size(); i++){
                for (int a = 0; a < position[i].size(); a++){
                    for (int b = 0; b < position[i][a].size(); b++){
                        //Calculate length, width and height
                        float dx = volume / (y * z);
                        float dy = volume / (x * z);
                        float dz = volume / (x * y);

                        //Draw Each Grid
                        DrawCube(position[i][a][b],dz, dy, dx, SKYBLUE);
                    }
                }
            }
        }

        //Update fluid physics
        void fluid_physics (Model* pipeModel){}

        //Update fluid position
        void update (){
            //Loop through the 3 Levels of the list
            for (int i = 0; i < position.size(); i++){
                for (int a = 0; a < position[i].size(); a++){
                    for (int b = 0; b < position[i][a].size(); b++){
                        //Update Fluid Position
                        position[i][a][b] += Vector3Scale(velocity[i][a][b], dT);
                    }
                }
            }
        }
};

//Create Pipe Object
export class Pipe {
    public:
        Model pipeModel;
        Vector3 position;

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
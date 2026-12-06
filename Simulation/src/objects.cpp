//Include necessary libraries
module;
#include <iostream>
#include <vector>
#include <cmath>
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
        double length;
        double width;
        double height;
        double dx;
        vector <vector<vector<double>>> pressure;
        vector <vector<vector<bool>>> is_wall;
        vector <vector<vector<double>>> alpha;

        //Create Constructor
        Pipe (char* fileName, Vector3 pos){
            //Initialise important variables
            pipeModel = LoadModel(fileName);
            position = pos;
            width = length / 2;
            height = length / 2;
            dx = length / x;
        }

        //Draw the Pipe
        void draw (){
            DrawModel(pipeModel, position, 1.0, RAYWHITE);
        }

        //Create deconstructor
        ~Pipe(){
            //Unload Model
            UnloadModel(pipeModel);
        }
};

//Create FluidSolver Object
export class FluidSolver {
    public:
        float ρ;
        float volume;
        float dT;
        float ΔP;
        float bulk_modulus;
        Pipe* pipe;
        vector <vector<vector<Vector3>>> velocity;
        Vector3 position;

        //Create constructor
        FluidSolver (float rho, float vol,float b_mod, char* fileName, Vector3 pipePos){
            //Initialise important variables
            ρ = rho;
            volume = vol;
            pipe = new Pipe (fileName, pipePos);
            bulk_modulus = b_mod;
        }

        //Draw Fluid
        void draw (){
            //Loop through the 3D List
            for (int i = 0; i < x; i++){
                for (int a = 0; a < y; a++){
                    for (int b = 0; b < z; b++){
                        //Check if water is in pipe
                        if (pipe->alpha[i][a][b] > 0){
                            //Draw Each Grid
                            DrawCube(position, pipe->dx, pipe->dx * pipe->alpha[i][a][b], pipe->dx, SKYBLUE);
                        }
                    }
                }
            }
        }

        //Draw Fluid starting position in pipe
        void init_fluid_pos (){
            //Declare percentage of extra cube that is filled up
            float frac_full = 0;

            //Calculate volume of cube
            float cube_vol = pow(pipe->dx, 3);

            //Calculate the total number of cubes for the fluid
            int cubes_no = volume / cube_vol;

            //Handle remainder if there is
            if (cubes_no * cube_vol != volume){
                //Calculate remainder
                float remainder = volume - (cubes_no * cube_vol);

                //Calculate  percentage remainder translates to in a grid cube
                float frac_full = remainder / cube_vol;
            }

            //Fill up cubes at the entrance

        }

        //Update fluid speed
        void fluid_speed (){
            //Loop through the 3D List
            for (int a = 0; a < x; a++){
                for (int b = 0; b < y; b++){
                    for (int c = 0; c < z; c++){
                        //Declare grid and surrounding pressure
                        float P_grid = pipe->pressure[a][b][c]; 
                        float P_back, P_front, P_down, P_up, P_left, P_right;

                        //Calculate surrounding pressures
                        if (!pipe->is_wall[a][b][c]){
                            P_back = pipe->pressure[a - 1][b][c] || !pipe->is_wall[a - 1][b][c] ? pipe->pressure[a - 1][b][c] : P_grid;
                            P_front = pipe->pressure[a + 1][b][c] || !pipe->is_wall[a + 1][b][c] ? pipe->pressure[a + 1][b][c] : P_grid;
                            P_down = pipe->pressure[a][b - 1][c] || !pipe->is_wall[a][b - 1][c] ? pipe->pressure[a][b - 1][c] : P_grid;
                            P_up = pipe->pressure[a][b + 1][c] || !pipe->is_wall[a][b + 1][c] ? pipe->pressure[a][b + 1][c] : P_grid;
                            P_left = pipe->pressure[a][b][c - 1]  || !pipe->is_wall[a][b][c - 1] ? pipe->pressure[a][b][c - 1] : P_grid;
                            P_right = pipe->pressure[a][b][c + 1] || !pipe->is_wall[a][b][c + 1] ? pipe->pressure[a][b][c + 1] : P_grid;
                        } else continue;

                        //Calculate acceleration for each direction
                        float a_x = (-1 / ρ) * ((P_front - P_back) / pipe->dx);
                        float a_y = (-1 / ρ) * ((P_up - P_down) / pipe->dx);
                        float a_z = (-1 / ρ) * ((P_left - P_right) / pipe->dx);

                        //Create acceleration vector
                        Vector3 acceleration = {a_x, a_y, a_z};

                        //Update velocity
                        velocity[a][b][c] += Vector3Scale(acceleration, dT);
                    }
                }
            }
        }

        //Update Pressure
        void fluid_pressure(){
            //Loop through the 3D List
            for (int a = 0; a < x; a++){
                for (int b = 0; b < y; b++){
                    for (int c = 0; c < z; c++){
                        //Declare surrounding velocities
                        float U_in = a != 0 || !pipe->is_wall[a - 1][b][c] ? velocity[a - 1][b][c].x : 0;
                        float U_out = a != x - 1 || !pipe->is_wall[a + 1][b][c] ? velocity[a + 1][b][c].x : 0;
                        float V_in = b != 0 || !pipe->is_wall[a][b - 1][c] ? velocity[a][b - 1][c].y : 0;
                        float V_out = b != y - 1 || !pipe->is_wall[a][b + 1][c] ? velocity[a][b + 1][c].y : 0;
                        float W_in = c != 0 || !pipe->is_wall[a][b][c - 1] ? velocity[a][b][c - 1].z : 0;
                        float W_out = c != z - 1 || !pipe->is_wall[a][b][c + 1] ? velocity[a][b][c + 1].z : 0;

                        //Calculate change in mass
                        float Δm = pow(pipe->dx, 2) * dT * ((U_in - U_out) + (V_in - V_out) + (W_in - W_out));

                        //Calculate change in volume
                        float ΔV = pipe->alpha[a][b][c] > 0 ? ρ * Δm : 0;

                        //Calculate cube volume
                        float V = pow(pipe->dx, 3);

                        //Calculate pressure
                        pipe->pressure[a][b][c] = bulk_modulus * (ΔV / V);
                    }
                }
            }
        }

        //Update fluid position
        void update (){
            //Loop through 3D List
        }

        //Create deconstructor
        ~FluidSolver(){
            //Delete pipe pointer
            delete pipe;
        }
};
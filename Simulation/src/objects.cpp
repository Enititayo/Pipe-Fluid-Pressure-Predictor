//Include necessary libraries
module;
#include <iostream>
#include <vector>
#include <cmath>
#include <raylib.h>
#include <raymath.h>
#include <fstream>
#include <cstdint>
#include <memory>
import variables;

export module objects;

//Use namespace std for clean writing
using namespace std;

//Create Pipe Object
export class Pipe {
    public:
        Model pipeModel;
        Vector3 origin;
        Vector3 position;
        double length;
        double width;
        double height;
        double dx;
        BoundingBox bb;
        vector <vector<vector<double>>> pressure;
        vector <vector<vector<bool>>> is_wall;
        vector <vector<vector<double>>> alpha;
        vector <vector<vector<Vector3>>> cell_pos;

        //Create Constructor
        Pipe (const char* fileName, Vector3 p_origin){
            //Initialise important variables
            pipeModel = LoadModel(fileName);
            origin = p_origin;
            pressure = vector <vector<vector<double>>>(x, vector<vector<double>> (y, vector<double> (z, 0)));
            is_wall = vector <vector<vector<bool>>>(x, vector<vector<bool>> (y, vector<bool> (z, true)));
            alpha = vector <vector<vector<double>>>(x, vector<vector<double>> (y, vector<double> (z, 0)));
            cell_pos = vector <vector<vector<Vector3>>>(x, vector<vector<Vector3>> (y, vector<Vector3> (z, {0, 0, 0})));
            bb = GetModelBoundingBox(pipeModel);
            length = bb.max.x - bb.min.x;
            width = length / 2;
            height = length / 2;
            dx = length / x;

            //Set Model position to line up with the origin
            position = {
                (float) origin.x - bb.min.x,
                (float) (origin.y + height / 2) - ((bb.min.y + bb.max.y) / 2),
                (float) (origin.z + width / 2) - ((bb.min.z + bb.max.z) / 2)
            };

            //Initialise cell position for each cell
            for (int a = 0; a < x; a++){
                for (int b = 0; b < y; b++){
                    for (int c = 0;  c < z; c++){
                        //Initiate position vector
                        Vector3 pos;

                        //Compute x, y, and z coordinates
                        pos.x = origin.x + (a + 0.5) * dx;
                        pos.y = origin.y + (b + 0.5) * dx;
                        pos.z = origin.z + (c + 0.5) * dx;

                        //Append each position to cell_pos
                        cell_pos[a][b][c] = pos;
                    }
                }
            }
        }

        //Properly populate is_wall vector
        void set_wall (){
            //Create matrix for in-world pipe position
            Matrix transform = MatrixTranslate(position.x, position.y, position.z);

            //Loop through 3D List
            for (int a = 0; a < x; a++){
                for (int b = 0; b < y; b++){
                    for (int c = 0; c < z; c++){
                        //Get cell position
                        Vector3 p = cell_pos[a][b][c];

                        //Get boundaries of the box
                        float minY = bb.min.y + position.y;
                        float maxY = bb.max.y + position.y;
                        float minZ = bb.min.z + position.z;
                        float maxZ = bb.max.z + position.z;

                         // Instantly skip empty air outside the pipe's Y/Z bounds
                        if (p.y < minY || p.y > maxY || p.z < minZ || p.z > maxZ) {
                            is_wall[a][b][c] = true;
                            continue;
                        }

                        //Check if the cell is surrounded on all 6 sides
                        bool hitUp = GetRayCollisionMesh({p, {0, 1, 0}}, pipeModel.meshes[0], transform).hit;
                        bool hitDown = GetRayCollisionMesh({p, {0, -1, 0}}, pipeModel.meshes[0], transform).hit;
                        bool hitRight = GetRayCollisionMesh({p, {0, 0, 1}}, pipeModel.meshes[0], transform).hit;
                        bool hitLeft = GetRayCollisionMesh({p, {0, 0, -1}}, pipeModel.meshes[0], transform).hit;

                        //Check if it is surrounded
                        bool surrounded = hitUp && hitDown && hitRight && hitLeft;

                        //Automatically a wall if not surrounded
                        if (!surrounded){
                            is_wall[a][b][c] = true;
                            continue;
                        }

                        //In the edge case scenario of a wall grid surrounded by wall grids
                        int hits = 0;
                        Vector3 rayOrigin = p;
                        Vector3 dir = {0.001f, 1.0f, 0.001f};

                        //Loop to count number of hits
                        while (true){
                            //Hit object
                            RayCollision hit = GetRayCollisionMesh({rayOrigin, dir}, pipeModel.meshes[0], transform);

                            //End while loop if no hit is recorded
                            if (!hit.hit) break;

                            //Update hit if there is a hit
                            hits++;

                            //Step position infinitesimally
                            rayOrigin = Vector3Add(hit.point, Vector3Scale(dir, 0.0001f));
                        }

                        //Update is_wall as appropriate
                        is_wall[a][b][c] = (hits % 2 == 1);

                        //cout << is_wall[a][b][c] ? 1 : 0;
                    }
                }
            }
        }

        //Write is_wall grid into binary file
        bool save_wall (const string& filePath){
            //Create file object
            ofstream file(filePath, ios::binary);

            if (file.is_open()){
                //Write dimensions header
                vector<int> dims {x, y, z};
                file.write(reinterpret_cast<const char*> (dims.data()), dims.size() * sizeof(int));

                //Create buffer to store actual data
                vector<uint8_t> buffer;
                buffer.reserve(x * y * z);

                //Loop through 3D List and fill up buffer
                for (int a = 0; a < x; a++){
                    for (int b = 0; b < y; b++){
                        for (int c = 0; c < z; c++){
                            buffer.push_back(is_wall[a][b][c] ? 1 : 0);
                        }
                    }
                }

                //Write buffer into file
                file.write(reinterpret_cast<const char*>(buffer.data()), buffer.size());

                //File saved successfully or not
                return file.good();
            }

            //Return false if file doesnt open
            return false;
        }

        //Draw the Pipe
        void draw (){
            DrawModelWires(pipeModel, position, 1.0f, Fade(RAYWHITE, 0.6f));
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
        float μ;
        float volume;
        float bulk_modulus;
        float ΔP_curr;
        Color fluidColor;
        unique_ptr<Pipe> pipe;
        vector <vector<float>> ΔP;
        vector <vector<vector<Vector3>>> velocity;
        vector <vector<vector<float>>> ρ_grid;
        vector <vector<vector<Vector3>>> acceleration;
        vector <vector<vector<double>>> Δα;
        vector <vector<vector<double>>> Δρ;
        Vector3 position;

        //Create constructor
        FluidSolver (float rho, float vol,float b_mod, const char* fileName, Vector3 pipePos, float viscosity, Color fColor){
            //Initialise important variables
            ρ = rho;
            volume = vol;
            pipe = make_unique<Pipe>(fileName, pipePos);
            bulk_modulus = b_mod;
            μ = viscosity;
            fluidColor = fColor;
            ΔP_curr = 0;
            velocity = vector <vector<vector<Vector3>>>(x, vector<vector<Vector3>> (y, vector<Vector3> (z, {0, 0, 0})));
            ρ_grid = vector <vector<vector<float>>>(x, vector<vector<float>> (y, vector<float> (z, 0)));
            acceleration = vector <vector<vector<Vector3>>>(x, vector<vector<Vector3>> (y, vector<Vector3> (z, {0, 0, 0})));
            Δα = vector <vector<vector<double>>>(x, vector<vector<double>> (y, vector<double> (z, 0)));
            Δρ = vector <vector<vector<double>>>(x, vector<vector<double>> (y, vector<double> (z, 0)));
            ΔP = vector <vector<float>>(step, vector<float>(2, 0));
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
                            DrawCube(pipe->cell_pos[i][a][b], pipe->dx, pipe->dx * pipe->alpha[i][a][b], pipe->dx, fluidColor);
                        }
                    }
                }
            }
        }

        //Calculate Multistep transient pressure for desired speed
        void calculate_pressure_differential (float dsrdSpeed){
            //Divide the length by the pressure step
            float Lstep = pipe->length / step;
            float pos_x = pipe->origin.x;

            //Populate the position in the 2D Pressure list
            for (int i = 0; i < step; i++){
                ΔP[i].at(0) = pos_x;
                pos_x += Lstep;
            }

            //Calculate number of grids in a length step
            int step_grids = Lstep / pipe->dx;

            //Calculate each pressure step
            for (auto& arr: ΔP){
                //Initialise important variables
                int x_grid_in = (arr.at(0) - pipe->origin.x) / pipe->dx;
                int x_grid_out = x_grid_in + step_grids;
                bool in_found = false;
                bool out_found = false;
                float height_in = 0;
                float height_out = 0;

                //Create vector to store radius across a step
                vector<float> radii;

                //Compute altitude of inlet
                for (int d = 0; d < y; d++){
                    for (int e = 0 ; e < z; e++){
                        if (!pipe->is_wall[x_grid_in][d][e]){
                            height_in = d * pipe->dx;
                            in_found = true;
                            break;
                        }
                    }

                    if (in_found) break;
                }

                //Compute altitude of outlet
                for (int f = 0; f < y; f++){
                    for (int g = 0 ; g < z; g++){
                        //Ensure it doesnt go out of index
                        if (x_grid_out >= x) x_grid_out = x - 1;
                        
                        if (!pipe->is_wall[x_grid_out][f][g]){
                            height_out = f * pipe->dx;
                            out_found = true;
                            break;
                        }
                    }

                    if (out_found) break;
                }

                //Loop through list to calculate radius across each slice
                for (x_grid_in; x_grid_in < x_grid_out; x_grid_in++){
                    //Initialise variable for counting empty grids across a slice
                    int empty_grid_count = 0;

                    //Loop throug the y and z grids
                    for (int b = 0; b < y; b++){
                        for (int c = 0; c < z; c++){
                            //Update empty grids count
                           if (!pipe->is_wall[x_grid_in][b][c]) empty_grid_count++;
                        }
                    }

                    //Calculate radius for the particular slice and add it to radii vector
                    float total_area = empty_grid_count * pipe->dx * pipe->dx;
                    float R = sqrtf(total_area / PI);
                    radii.push_back(R);
                }

                //Calculate sum of radii
                float sum = 0;
                for (auto num: radii) sum += num;

                //Calculate mean radius and required pressure for length step
                float R_avg = sum / radii.size();
                float pressure = (ρ * g * (height_out - height_in)) + ((8 * μ * Lstep * dsrdSpeed) / (R_avg * R_avg));
                arr.at(1) = pressure;
            }
        }

        //Update pressure_differential
        void update_pressure_differential(){
            //Create a vector to hold the x_position of cells in water
            vector<float> x_pos;

            //Loop through the 3D List
            for (int a = 0; a < x; a++){
                for (int b = 0; b < y; b++){
                    for (int c = 0; c < z; c++){
                        if (pipe->alpha[a][b][c] > 0) x_pos.push_back(pipe->cell_pos[a][b][c].x);
                    }
                }
            }

            float sum = 0;

            //Iterate through position list to find sum
            for (auto p: x_pos) sum += p;

            //Calculate mean x position
            float x_mean = sum / x_pos.size();

            //Set current pressure differential
            ΔP_curr = ΔP[0][1];
            for (int d = 0; d < (int)ΔP.size(); d++) {
                if (x_mean >= ΔP[d][0]) {
                    ΔP_curr = ΔP[d][1];
                } else {
                    break;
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
                frac_full = remainder / cube_vol;
            }

            //Fill up the open cells
            int placed = 0;
            for (int a = 0; a < x; a++){
                for (int b = 0; b < y; b++){
                    for (int c = 0; c < z; c++){
                        //Skip the pipe walls
                        if (pipe->is_wall[a][b][c]) continue;

                        if (placed < cubes_no){
                            pipe->alpha[a][b][c] = 1.0;
                            ρ_grid[a][b][c] = ρ;
                            placed++;
                        } else if (placed == cubes_no && frac_full > 0){
                            //The one partly filled cube
                            pipe->alpha[a][b][c] = frac_full;
                            ρ_grid[a][b][c] = ρ;
                            placed++;
                        } else {
                            //Exit once volume has being filled up
                            return;
                        }
                    }
                }
            }

            //Warning output for overly large volume
            cout << "Warning: the pipe is too small for this volume of fluid\n";
        }

        //Update fluid speed
        void fluid_speed (){
            //Calculate CSA of cube
            float dx2 = pipe->dx * pipe->dx;

            //Loop through the 3D List
            for (int a = 0; a < x; a++){
                for (int b = 0; b < y; b++){
                    for (int c = 0; c < z; c++){
                        //Declare grid and surrounding pressure
                        float P_grid = pipe->pressure[a][b][c]; 
                        float P_back, P_front, P_down, P_up, P_left, P_right;

                        //Calculate surrounding pressures
                        if (!pipe->is_wall[a][b][c] && pipe->alpha[a][b][c] > 0){
                            P_back = a != 0 ? !pipe->is_wall[a - 1][b][c] ? pipe->pressure[a - 1][b][c] : P_grid : P_grid;
                            P_front = a != x - 1 ? !pipe->is_wall[a + 1][b][c] ? pipe->pressure[a + 1][b][c] : P_grid : P_grid;
                            P_down = b != 0 ? !pipe->is_wall[a][b - 1][c] ? pipe->pressure[a][b - 1][c] : P_grid : P_grid;
                            P_up = b != y - 1 ? !pipe->is_wall[a][b + 1][c] ? pipe->pressure[a][b + 1][c] : P_grid : P_grid;
                            P_left = c != 0  ? !pipe->is_wall[a][b][c - 1] ? pipe->pressure[a][b][c - 1] : P_grid : P_grid;
                            P_right = c != z - 1 ? !pipe->is_wall[a][b][c + 1] ? pipe->pressure[a][b][c + 1] : P_grid : P_grid;
                        } else {
                            //Set velocity at wall to zero
                            velocity[a][b][c] = {0, 0, 0};
                            continue;
                        };

                        //Calculate acceleration for each direction
                        float a_x = (-1 / ρ_grid[a][b][c]) * ((P_front - P_back) / (2 * pipe->dx));
                        float a_y = (-1 / ρ_grid[a][b][c]) * ((P_up - P_down) / (2 * pipe->dx)) - g;
                        float a_z = (-1 / ρ_grid[a][b][c]) * ((P_right - P_left) / (2 * pipe->dx));

                        //Compute velocity of surrounding grids
                        Vector3 V_back = a != 0 ? !pipe->is_wall[a - 1][b][c] ? velocity[a - 1][b][c] : Vector3 {0, 0, 0} : Vector3 {0, 0, 0};
                        Vector3 V_front = a != x - 1 ? !pipe->is_wall[a + 1][b][c] ? velocity[a + 1][b][c] : Vector3 {0, 0, 0} : Vector3 {0, 0, 0};
                        Vector3 V_down = b != 0 ? !pipe->is_wall[a][b - 1][c] ? velocity[a][b - 1][c] : Vector3 {0, 0, 0} : Vector3 {0, 0, 0};
                        Vector3 V_up = b != y - 1 ? !pipe->is_wall[a][b + 1][c] ? velocity[a][b + 1][c] : Vector3 {0, 0, 0} : Vector3 {0, 0, 0};
                        Vector3 V_left = c != 0  ? !pipe->is_wall[a][b][c - 1] ? velocity[a][b][c - 1] : Vector3 {0, 0, 0} : Vector3 {0, 0, 0};
                        Vector3 V_right = c != z - 1 ? !pipe->is_wall[a][b][c + 1] ? velocity[a][b][c + 1] : Vector3 {0, 0, 0} : Vector3 {0, 0, 0}; 

                        //Apply viscosity
                        Vector3 nudge = ((V_front + V_back + V_up + V_down + V_right + V_left) - Vector3Scale(velocity[a][b][c], 6)) / dx2;
                        float v = μ / ρ_grid[a][b][c];
                        Vector3 fluidFriction = v * nudge;

                        //Create acceleration vector
                        acceleration[a][b][c] = Vector3 {a_x, a_y, a_z} + fluidFriction;
                    }
                }
            }

            //Loop through 3D List to update velocity
             for (int d = 0; d < x; d++){
                for (int e = 0; e < y; e++){
                    for (int f = 0; f < z; f++){
                        //Update velocity
                        velocity[d][e][f] += Vector3Scale(acceleration[d][e][f], dT);

                        //Declare velocity reference of current grid
                        Vector3& v = velocity[d][e][f];

                        //Ensure non penetration
                        if (d != x - 1 && pipe->is_wall[d + 1][e][f] && v.x > 0) v.x = 0;
                        if (d != 0     && pipe->is_wall[d - 1][e][f] && v.x < 0) v.x = 0;
                        if (e != y - 1 && pipe->is_wall[d][e + 1][f] && v.y > 0) v.y = 0;
                        if (e != 0     && pipe->is_wall[d][e - 1][f] && v.y < 0) v.y = 0;
                        if (f != z - 1 && pipe->is_wall[d][e][f + 1] && v.z > 0) v.z = 0;
                        if (f != 0     && pipe->is_wall[d][e][f - 1] && v.z < 0) v.z = 0;
                    }
                }
            }
        }

        //Update Pressure
        void fluid_pressure(){
            //Calculate CSA and volume of cube
            float dx2 = pipe->dx * pipe->dx;
            float V = dx2 * pipe->dx;

            //Loop through the 3D List
            for (int a = 0; a < x; a++){
                for (int b = 0; b < y; b++){
                    for (int c = 0; c < z; c++){
                        //Declare surrounding velocities
                        float U_in = a != 0 ? !pipe->is_wall[a - 1][b][c] ? velocity[a - 1][b][c].x : 0 : 0;
                        float U_out = a != x - 1 ? !pipe->is_wall[a + 1][b][c] ? velocity[a + 1][b][c].x : 0 : 0;
                        float V_in = b != 0 ? !pipe->is_wall[a][b - 1][c] ? velocity[a][b - 1][c].y : 0 : 0;
                        float V_out = b != y - 1 ? !pipe->is_wall[a][b + 1][c] ? velocity[a][b + 1][c].y : 0 : 0;
                        float W_in = c != 0 ? !pipe->is_wall[a][b][c - 1] ? velocity[a][b][c - 1].z : 0 : 0;
                        float W_out = c != z - 1 ? !pipe->is_wall[a][b][c + 1] ? velocity[a][b][c + 1].z : 0 : 0;

                        //Calculate change in volume
                        float ΔV = dx2 * dT * ((U_in - U_out) + (V_in - V_out) + (W_in - W_out));

                        //Calculate pressure
                        pipe->pressure[a][b][c] += bulk_modulus * (ΔV / V);
                    }
                }
            }

            //Loop through 3D List
            for (int d = 0; d < x; d++){
                for (int e = 0; e < y; e++){
                    for (int f = 0; f < z; f++){
                        //Skip if grid is not pipe opening
                        if (pipe->is_wall[d][e][f]) continue;

                        //Apply inlet pressure to the rearmost x cell
                        if (pipe->alpha[d][e][f] > 0.0f){
                            if (d != 0){
                                if (pipe->alpha[d - 1][e][f] == 0.0f && !pipe->is_wall[d - 1][e][f]) pipe->pressure[d][e][f] = ΔP_curr;
                            } else pipe->pressure[d][e][f] = ΔP_curr;
                        }
                    }
                }
            }
        }

        //Update fluid position
        void update (){
            //Zero out change in alpha
            for (auto& plane : Δα)
                for (auto& row : plane)
                    fill(row.begin(), row.end(), 0.0);

            //Zero out change in density
            for (auto& plane: Δρ)
                for (auto& row: plane)
                    fill(row.begin(), row.end(), 0.0);

            //Calculate maximum cube volume
            float cube_vol = pow(pipe->dx, 3);
            
            //Loop through 3D List
            for (int a = 0; a < x; a++){
                for (int b = 0; b < y; b++){
                    for (int c = 0; c < z; c++){
                        //Check if there is water in the grid
                        if (pipe->alpha[a][b][c] > 0){
                            //Calculate distance covered in each direction
                            float distance_X = velocity[a][b][c].x * dT;
                            float distance_Y = velocity[a][b][c].y * dT;
                            float distance_Z = velocity[a][b][c].z * dT;

                            //Calculate volume lost in each direction
                            float vol_X = pow(pipe->dx, 2) * distance_X;
                            float vol_Y = pow(pipe->dx, 2) * distance_Y;
                            float vol_Z = pow(pipe->dx, 2) * distance_Z;

                            //Calculate current cube volume
                            float curr_vol = pipe->alpha[a][b][c] * cube_vol;
                            float total_vol = fabsf(vol_X) + fabsf(vol_Y) + fabsf(vol_Z);
                            float vol_X_new, vol_Y_new, vol_Z_new;

                            //Check if volume lost is more than volume in vube
                            if (total_vol > curr_vol){
                                vol_X_new = (vol_X / total_vol) * curr_vol;
                                vol_Y_new = (vol_Y / total_vol) * curr_vol;
                                vol_Z_new = (vol_Z / total_vol) * curr_vol;
                            }

                            //Calculate fraction of volume lost relative to volume of a filled cube
                            float frac_grid_X = total_vol > curr_vol ? fabsf(vol_X_new) / cube_vol: fabsf(vol_X) / cube_vol;
                            float frac_grid_Y = total_vol > curr_vol ? fabsf(vol_Y_new) / cube_vol: fabsf(vol_Y) / cube_vol;
                            float frac_grid_Z = total_vol > curr_vol ? fabsf(vol_Z_new) / cube_vol: fabsf(vol_Z) / cube_vol;

                            //Calculate actual instantaneous density 
                            float ρ_act = ρ_grid[a][b][c] + Δρ[a][b][c];

                            //Update cube volume
                            float curr_alpha = pipe->alpha[a][b][c] + Δα[a][b][c] - (frac_grid_X + frac_grid_Y + frac_grid_Z);
                            float curr_mass = curr_alpha * cube_vol * ρ_act;
                            float fullNormalMass = cube_vol * ρ;
                            if (curr_mass > fullNormalMass){
                                Δα[a][b][c] += 1.0  - (pipe->alpha[a][b][c] + Δα[a][b][c]);
                                Δρ[a][b][c] += (curr_mass / cube_vol) - ρ_act;
                            } else {
                                Δρ[a][b][c] += ρ - ρ_act;
                                Δα[a][b][c] += (curr_mass / (ρ * cube_vol)) - (pipe->alpha[a][b][c] + Δα[a][b][c]);
                            }

                            //Handle volume loss in X direction
                            if (vol_X > 0){
                                //Prevent out of bounds
                                if (a == x - 1) {
                                    pipe->alpha[a][b][c] -= frac_grid_X;
                                } else {
                                    //If cell is empty, set density to default
                                    if (ρ_grid[a + 1][b][c] == 0 && Δρ[a + 1][b][c] == 0) ρ_grid[a + 1][b][c] = ρ;

                                    //Calculate the new volume fraction in the cell being affected and current density
                                    float ρ_curr = ρ_grid[a + 1][b][c] + Δρ[a + 1][b][c];
                                    float new_alpha = pipe->alpha[a + 1][b][c] + Δα[a + 1][b][c] + (frac_grid_X * (ρ_act / ρ_curr));

                                    //Check if the cell was full or has been become full and increase water density to reflect congestion
                                    if (new_alpha > 1.0){
                                        float mass_X = new_alpha * cube_vol * ρ_curr;

                                        Δρ[a + 1][b][c] += (mass_X / cube_vol) - ρ_curr;

                                        Δα[a + 1][b][c] += 1.0 - (pipe->alpha[a + 1][b][c] + Δα[a + 1][b][c]);
                                    } else Δα[a + 1][b][c] += new_alpha - (pipe->alpha[a + 1][b][c] + Δα[a + 1][b][c]);
                                }
                            } else if (vol_X == 0) {} else {
                                //Prevent out of bounds
                                if (a == 0){
                                    pipe->alpha[a][b][c] -= frac_grid_X;
                                } else {
                                    //If cell is empty, set density to default
                                    if (ρ_grid[a - 1][b][c] == 0 && Δρ[a - 1][b][c] == 0) ρ_grid[a - 1][b][c] = ρ;

                                    //Calculate the new volume fraction in the cell being affected and current density
                                    float ρ_curr = ρ_grid[a - 1][b][c] + Δρ[a - 1][b][c];
                                    float new_alpha = pipe->alpha[a - 1][b][c] + (frac_grid_X * (ρ_act / ρ_curr)) + Δα[a - 1][b][c];

                                    //Check if the cell was full or has been become full and increase water density to reflect congestion
                                    if (new_alpha > 1.0){
                                        float mass_X = new_alpha * cube_vol * ρ_curr;

                                        Δρ[a - 1][b][c] += (mass_X / cube_vol) - ρ_curr;

                                        Δα[a - 1][b][c] +=  1.0 - (pipe->alpha[a - 1][b][c] + Δα[a - 1][b][c]);
                                    } else Δα[a - 1][b][c] += new_alpha - (pipe->alpha[a - 1][b][c] + Δα[a - 1][b][c]);
                                }
                            }

                            //Handle volume loss in Y direction
                            if (vol_Y > 0){
                                //Prevent out of bounds
                                if (b == y - 1){
                                    pipe->alpha[a][b][c] -= frac_grid_Y;
                                } else {
                                    //If cell is empty, set density to default
                                    if (ρ_grid[a][b + 1][c] == 0 && Δρ[a][b + 1][c] == 0) ρ_grid[a][b + 1][c] = ρ;

                                    //Calculate the new volume fraction in the cell being affected and current density
                                    float ρ_curr = ρ_grid[a][b + 1][c] + Δρ[a][b + 1][c];
                                    float new_alpha = pipe->alpha[a][b + 1][c] + (frac_grid_Y * (ρ_act / ρ_curr)) + Δα[a][b + 1][c];

                                    //Check if the cell was full or has been become full and increase water density to reflect congestion
                                    if (new_alpha > 1.0){
                                        float mass_Y = new_alpha * cube_vol * ρ_curr;

                                        Δρ[a][b + 1][c] += (mass_Y / cube_vol) - ρ_curr;

                                        Δα[a][b + 1][c] +=  1.0 - (pipe->alpha[a][b + 1][c] + Δα[a][b + 1][c]);
                                    } else Δα[a][b + 1][c] += new_alpha - (pipe->alpha[a][b + 1][c] + Δα[a][b + 1][c]);
                                }
                            } else if (vol_Y == 0) {} else {
                                //Prevent out of bounds
                                if (b == 0){
                                    pipe->alpha[a][b][c] -= frac_grid_Y;
                                } else {
                                    //If cell is empty, set density to default
                                    if (ρ_grid[a][b - 1][c] == 0 && Δρ[a][b - 1][c]) ρ_grid[a][b - 1][c] = ρ;

                                    //Calculate the new volume fraction in the cell being affected and current density
                                    float ρ_curr = ρ_grid[a][b - 1][c] + Δρ[a][b - 1][c];
                                    float new_alpha = pipe->alpha[a][b - 1][c] + (frac_grid_Y * (ρ_act / ρ_curr)) + Δα[a][b - 1][c];

                                    //Check if the cell was full or has been become full and increase water density to reflect congestion
                                    if (new_alpha > 1.0){
                                        float mass_Y = new_alpha * cube_vol * ρ_curr;

                                        Δρ[a][b - 1][c] += (mass_Y / cube_vol) - ρ_curr;

                                        Δα[a][b - 1][c] +=  1.0 - (pipe->alpha[a][b - 1][c] +  Δα[a][b - 1][c]);
                                    } else Δα[a][b - 1][c] += new_alpha - (pipe->alpha[a][b - 1][c] +  Δα[a][b - 1][c]);
                                }
                            }

                            //Handle volume loss in Z direction
                            if (vol_Z > 0){
                                //Prevent out of bounds
                                if (c == z - 1){
                                    pipe->alpha[a][b][c] -= frac_grid_Z;
                                } else {
                                    //If cell is empty, set density to default
                                    if (ρ_grid[a][b][c + 1] == 0 && Δρ[a][b][c + 1]) ρ_grid[a][b][c + 1] = ρ;

                                    //Calculate the new volume fraction in the cell being affected and current density
                                    float ρ_curr = ρ_grid[a][b][c + 1] + Δρ[a][b][c + 1];
                                    float new_alpha = pipe->alpha[a][b][c + 1] + (frac_grid_Z * (ρ_act / ρ_curr)) + Δα[a][b][c + 1];

                                    //Check if the cell was full or has been become full and increase water density to reflect congestion
                                    if (new_alpha > 1.0){
                                        float mass_Z = new_alpha * cube_vol * ρ_curr;

                                        Δρ[a][b][c + 1] += (mass_Z / cube_vol) - ρ_curr;

                                        Δα[a][b][c + 1] +=  1.0 - (pipe->alpha[a][b][c + 1] + Δα[a][b][c + 1]);
                                    } else Δα[a][b][c + 1] += new_alpha - (pipe->alpha[a][b][c + 1] + Δα[a][b][c + 1]);
                                }
                            } else if (vol_Z == 0) {} else {
                                if (c == 0){
                                    pipe->alpha[a][b][c] -= frac_grid_Z;
                                } else {
                                    //If cell is empty, set density to default
                                    if (ρ_grid[a][b][c - 1] == 0 && Δρ[a][b][c - 1]) ρ_grid[a][b][c - 1] = ρ;

                                    //Calculate the new volume fraction in the cell being affected and current density
                                    float ρ_curr = ρ_grid[a][b][c - 1] + Δρ[a][b][c - 1];
                                    float new_alpha = pipe->alpha[a][b][c - 1] + (frac_grid_Z * (ρ_act / ρ_curr)) + Δα[a][b][c - 1];

                                    //Check if the cell was full or has been become full and increase water density to reflect congestion
                                    if (new_alpha > 1.0){
                                        float mass_Z = new_alpha * cube_vol * ρ_curr;

                                        Δρ[a][b][c - 1] += (mass_Z / cube_vol) - ρ_curr;

                                        Δα[a][b][c - 1] += 1.0 - (pipe->alpha[a][b][c - 1] + Δα[a][b][c - 1]);
                                    } else Δα[a][b][c - 1] += new_alpha - (pipe->alpha[a][b][c - 1] + Δα[a][b][c - 1]);
                                }
                            }
                        }
                    }
                }
            }

            //Loop through 3D List to update
            for (int d = 0; d < x; d++){
                for (int e = 0; e < y; e++){
                    for (int f = 0; f < z; f++){
                        //Update density
                        ρ_grid[d][e][f] += Δρ[d][e][f];

                        //Update water percentage per grid
                        pipe->alpha[d][e][f] += Δα[d][e][f];
                    }
                }
            }
        }
};
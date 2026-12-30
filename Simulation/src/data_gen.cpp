//Include necessary libraries
#include <iostream>
#include <random>
#include <raylib.h>
#include <raymath.h>
#include <fstream>
#include <string>
import objects;
import variables;

//Use namespace std for clean writing
using namespace std;

//Create data generation function
void generate_data (){
    //Create vectors for each feature being stored
    vector<float> bulk_mod;
    vector<float> velocity;
    vector<float> density;
    vector<float> volume;
    vector<float> viscosity;
    vector<float> dx;
    vector<string> bin_Path;
    vector<vector<float>> avg_csa;
    vector<vector<float>> pressure;

    //Obtain a random seed from the hardware
    random_device rd;

    //Seed the Mersenne twister engine
    mt19937 gen(rd());

    // Prevent the window from ever appearing on screen
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(1, 1, "Generate Data");

    //Loop through the 2000 pipes
    for (int i = 0; i < 2000; i++){
        //Specify the range for each feature
        uniform_real_distribution<float> dist_rho(750.0f, 1500.0f);
        uniform_real_distribution<float> dist_vol(1.0f, 15.0f);
        uniform_real_distribution<float> dist_μ(0.0007f, 1.0f);
        uniform_real_distribution<float> dist_v(0.2f, 12.0f);

        //Generate range for randomised features
        float rho = dist_rho(gen);
        float vol = dist_vol(gen);
        float μ = dist_μ(gen);
        float speed = dist_v(gen);
        float b_mod = rho * 5;

        //Create new array for current pressure steps and raw velocity
        vector<float> pressure_step;
        float v_tot = 0;
        float alpha_sum = 0;

        //Get file path for particular pipe
        string strPath = "../3D_Modeling/Training_Models/Pipe_" + to_string(i) + ".obj";
        const char* filePath = strPath.c_str();

        //Create FluidSolver object
        FluidSolver Fluid_Sys {rho, vol, b_mod, filePath, {0, 0, 0}, μ, BLUE};

        //Prepare fluid
        Fluid_Sys.pipe->set_wall();
        Fluid_Sys.init_fluid_pos();
        Fluid_Sys.calculate_pressure_differential(speed);

        //Save Pipe Geometry
        string path = "../../Model/data/Pipe_Geometry/Pipe_" + to_string(i) + ".bin";
        const char* binPath = path.c_str();
        Fluid_Sys.pipe->save_wall(binPath);

        //Populate all features except velocity
        bulk_mod.push_back(Fluid_Sys.bulk_modulus);
        density.push_back(Fluid_Sys.ρ);
        volume.push_back(Fluid_Sys.volume);
        viscosity.push_back(Fluid_Sys.μ);
        avg_csa.push_back(Fluid_Sys.csa);
        dx.push_back(Fluid_Sys.pipe->dx);
        bin_Path.push_back("Pipe_" + to_string(i) + ".bin");

        //Populate pressure step array for pressure feature 
        for (auto arr: Fluid_Sys.ΔP){
            pressure_step.push_back(arr[1]);
        }

        //Populate actual pressure feature
        pressure.push_back(pressure_step);

        //Track step and max_step
        int step = 0;
        int max_step = 5000;

        //Data Generation loop
        while (step < max_step){
            //Update fluid physics
            Fluid_Sys.update_pressure_differential();
            Fluid_Sys.fluid_pressure();
            Fluid_Sys.fluid_speed();
            Fluid_Sys.update();

            //Break out of loop once mass is little
            float total_mass = Fluid_Sys.volume * Fluid_Sys.ρ;
            float mass_left = total_mass - Fluid_Sys.mass_out;
            if (mass_left < 0.15 * total_mass) break;

            if (step % 100 == 0){
                //Calculate velocity at current step
                for (int a = 0; a < x; a++){
                    for (int b = 0; b < y; b++){
                        for (int c= 0; c < z; c++){
                            if (Fluid_Sys.pipe->alpha[a][b][c] > 0.01f) {
                                v_tot += Vector3Length(Fluid_Sys.velocity[a][b][c]) * Fluid_Sys.pipe->alpha[a][b][c];
                                alpha_sum += Fluid_Sys.pipe->alpha[a][b][c];
                            }
                        }
                    }
                }
            }
        }

        //Populate velocity
        velocity.push_back(v_tot / alpha_sum);

        //Print out each iteration
        cout << "Pipe " << i << ", Target: " << speed << "m/s, " << "Actual: " << v_tot / alpha_sum << "m/s\n";
    }

    //Size of array
    int len = velocity.size();
    int step_1 = (len * 17) / 20;

    //Create File
    fstream file;

    //Open file
    file.open("../../Model/data/pipe_pressure_train.csv");

    //Populate file
    if (file.is_open()){
        //Write header
        file << "Geometry Name,dx,Bulk Modulus,Velocity,Density,Volume,Viscosity,";

        for (int i = 1; i <= avg_csa[0].size(); i++) {
            file << "A_" << i << ",";
        }

        for (int i = 1; i <= pressure[0].size(); i++) {
            file << "P_" << i << (i == pressure[0].size() ? "\n" : ",");
        }

        //Write values
        for (int a = 0; a < step_1; a++){
            file << bin_Path[a] << "," << dx[a] << "," << bulk_mod[a] << "," << velocity[a] << "," << density[a] << "," << volume[a] << "," << viscosity[a] << ",";

            for (int c = 0; c < avg_csa[a].size(); c++) {
                file << avg_csa[a][c] << ",";
            }

            for (int b = 0; b < pressure[a].size(); b++) {
                file << pressure[a][b] << (b == 19 ? "\n" : ",");
            }
        }
    }

    //Close file
    file.close();

    //Create Test Data File
    fstream fileT;

    //Open test data file
    fileT.open("../../Model/data/pipe_pressure_test.csv");

    //Populate test data file
    if (fileT.is_open()){
        //Write header
        fileT << "Geometry Name,dx,Bulk Modulus,Velocity,Density,Volume,Viscosity,";

        for (int i = 1; i <= avg_csa[0].size(); i++) {
            fileT << "A_" << i << ",";
        }

        for (int i = 1; i <= pressure[0].size(); i++) {
            fileT << "P_" << i << (i == pressure[0].size() ? "\n" : ",");
        }

        //Write values
        for (int a = step_1; a < len; a++){
            fileT << bin_Path[a] << "," << dx[a] << "," << bulk_mod[a] << "," << velocity[a] << "," << density[a] << "," << volume[a] << "," << viscosity[a] << ",";

            for (int c = 0; c < avg_csa[a].size(); c++) {
                fileT << avg_csa[a][c] << ",";
            }

            for (int b = 0; b < pressure[a].size(); b++) {
                fileT << pressure[a][b] << (b == 19 ? "\n" : ",");
            }
        }
    }

    //Close test data file
    fileT.close();

    //Close Window
    CloseWindow();
}

//Execution function
int main (){
    //Generate data
    generate_data();

    return 0;
}
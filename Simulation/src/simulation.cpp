//Include necessary libraries
#include <iostream>
#include <raylib.h>
#include <raymath.h>
import objects;
import variables;

//Use namespace std for clean writing
using namespace std;

//Create simulation function
void run_simulation (float rho, float vol,float b_mod, const char* fileName, Vector3 pipePos, float viscosity, Color color, float speed){
    //Smoother Edges
    SetConfigFlags(FLAG_MSAA_4X_HINT);

    //Initialise window
    InitWindow(1600, 900, "Fluid Flow Simulation");

    //Set Target FPS
    SetTargetFPS(FPS);

    //Create FluidSolver object
    FluidSolver Fluid_Sys {rho, vol, b_mod, fileName, pipePos, viscosity, color};

    //Prepare fluid
    Fluid_Sys.pipe->set_wall();
    Fluid_Sys.init_fluid_pos();
    Fluid_Sys.calculate_pressure_differential(speed);

    //Create camera
    Camera3D camera {0};

    //Initialise camera variables
    Vector3 pPos = Fluid_Sys.pipe->position;
    camera.position = {pPos.x - 8, pPos.y + 10, pPos.z + 21};
    camera.up = {0.0, 1.0, 0.0};
    camera.target = pPos;
    camera.projection = CAMERA_PERSPECTIVE;
    camera.fovy = 45.0f;

    //Create important variables
    int frame = 0;
    float v_tot = 0;
    float alpha_sum = 0;

    //Simulation loop
    while (!WindowShouldClose()){
        //Update fluid physics
        Fluid_Sys.update_pressure_differential();
        Fluid_Sys.fluid_pressure();
        Fluid_Sys.fluid_speed();
        Fluid_Sys.update();

        //Break out of loop once mass is little
        float total_mass = Fluid_Sys.volume * Fluid_Sys.ρ;
        float mass_left = total_mass - Fluid_Sys.mass_out;
        if (mass_left < 0.15 * total_mass) break;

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

        //Start Drawing
        BeginDrawing();
            //Set Background to Black for contrast
            ClearBackground(DARKGRAY);

            //Enter 3D Mode
            BeginMode3D(camera);
                //Draw Pipe
                Fluid_Sys.pipe->draw();

                //Draw Fluid flowing through it
                Fluid_Sys.draw();

            //End 3D Mode
            EndMode3D();

            //Update frame count
            frame++;

            //Calculate Time
            float time = frame * dT;

            //On Screen Text
            DrawText(TextFormat("Time: %0.2f s", time), 1400, 30, 20, RED);
            DrawText(TextFormat("Avg. Speed: %0.2f m/s", v_tot / alpha_sum), 1300, 60, 20, RED);
            DrawText(TextFormat("Mass Left: %0.2f kg", mass_left), 10, 30, 20, RED);

        //End Drawing
        EndDrawing();
    }

    //Close Window
    CloseWindow();
}

//Run simulation with trained model
void test_model_simulation (){}

//Execution function
int main (){
    //Run simulation
    run_simulation(1000, 1.5, 5000, "../3D_Modeling/SimPipe.obj", {0, 0, 0}, 0.001, SKYBLUE, 10);

    return 0;
}
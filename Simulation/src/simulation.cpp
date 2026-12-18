//Include necessary libraries
#include <iostream>
#include <raylib.h>
#include <raymath.h>
import objects;
import variables;

//Use namespace std for clean writing
using namespace std;

//Create simulation function
void run_simulation (float rho, float vol,float b_mod, char* fileName, Vector3 pipePos, float viscosity, Color color, float speed){
    //Smoother Edges
    SetConfigFlags(FLAG_MSAA_4X_HINT);

    //Initialise window
    InitWindow(1600, 900, "Fluid Flow Simulation");

    //Set Target FPS
    SetTargetFPS(FPS);

    //Create FluidSolver object
    FluidSolver Fluid_Sys {rho, vol, b_mod, fileName, pipePos, viscosity, color};

    //Create camera
    Camera3D camera {0};

    //Initialise camera variables
    Vector3 pPos = Fluid_Sys.pipe->position;
    camera.position = {pPos.x + 2, pPos.y + 5, pPos.z + 5};
    camera.up = {0.0, 1.0, 0.0};
    camera.target = pPos;
    camera.projection = CAMERA_PERSPECTIVE;
    camera.fovy = 45.0f;

    //Create important variables
    int frame = 0;

    //Simulation loop
    while (!WindowShouldClose()){
        //Prepare fluid in first frame
        if (frame == 0){
            Fluid_Sys.pipe->set_wall();
            Fluid_Sys.init_fluid_pos();
            Fluid_Sys.calculate_pressure_differential(speed);
        }

        //Update fluid physics
        Fluid_Sys.update_pressure_differential();
        Fluid_Sys.fluid_pressure();
        Fluid_Sys.fluid_speed();
        Fluid_Sys.update();

        //Start Drawing
        BeginDrawing();
            //Set Background to Black for contrast
            ClearBackground(BLACK);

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

        //End Drawing
        EndDrawing();
    }
}

//Run simulation with trained model
void test_model_simulation (){}

//Execution function
int main (){
    return 0;
}
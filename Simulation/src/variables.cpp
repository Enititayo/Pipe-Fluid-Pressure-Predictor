//Include necessary libraries and make a module for exporting
module;
#include <iostream>

//Export module name
export module variables;

//Use namespace std for clean writing
using namespace std;

//Gravitational acceleration
export float g = 9.81f;

//Fixed time step
export float dT = 1.0f / 500.0f;

//Frame per second
export int FPS = 500;

//Pressure step number
export int step = 20;

//Dimensions for container of pipe
export int x = 128;
export int y = 64;
export int z = 64;
//Include necessary libraries and make a module for exporting
module;
#include <iostream>

//Export module name
export module variables;

//Use namespace std for clean writing
using namespace std;

//Declare important variables
export float gravity = 9.81;
export int x = 128;
export int y = 64;
export int z = 64;
export int dx;
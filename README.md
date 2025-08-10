Ebrar Ozturk
201101011
Assignment2
------------

# The Operating system to run the program: Windows 11

------------

# Instructions:

Create an empty project on visual studio(2022),
Select "place solution and project in the same directory",
Place "initshader.cpp" and "space_simulation.cpp" to the solution explorer's Source Files
Place "Angel.h", "ChechError.h", "mat.h", "vec.h" to the solution explorer's Header Files
Place "fshader21a.glsl" and "vshader21.glsl"  where the executable will be located.
Select x86 from the combobox, located next to Debug combobox.(cofiguration manager)
Hit f5, program must be compiled and run.

(I assume "freeglut 3.0.0 MSVC" and "glew-2.2.0-win32" include, lib, bin files are correctly placed and added as "Additional Dependencies", "Additional Library Directories" and “Additional Include Directories".)

In my system, the directions for include, lib, bin files are located as follows:
(
	"eglew.h", "glew.h", "glxew.h", "wglew.h", "freeglut.h", "freeglut_ext.h", "freeglut_std.h", "glut.h" => C:\Program Files (x86)\Windows Kits\10\Include\10.0.22621.0\um\gl,	
	"freeglut.lib", "glew32.lib", "glew32s" => C:\Program Files (x86)\Windows Kits\10\Lib\10.0.22621.0\um\x86, 
	"glew32.dll", "freeglut.dll" => C:\Windows\SysWOW64
)

------------

# Overview and Notes

- The simulation implements the main purposes, but has no extra feature.
- I created 5 vertex array objects and draw them seperately.
- The checkerboard's only black tiles are drawn.
- Most of the variables can be changed to arrange the scene such as planet_scale.
- The ship moves only to the positive way that it is directed. Its speed cannot be negative if 'a' key is pressed repeatedly. but 'd' key can speed it up limitlessly.
	However, the station's rotate speed can be negative and it can rotate around z axis and -y direction, again there is no speed limit.
- In pause mode and single step mode, view mode can be changed (for debugging)
- When the single step mode is activated, the program stays in that mode (cannot resume once 'o' is pressed)
- Single step prints only the location and direction of moving objects.(static ones like planets and their rings are not printed)
- All h files must be located at the same direction, otherwise #include's gives error.

------------

# Source Files:

Angel.h
CheckError.h
fshader53.glsl
initshader.cpp
mat.h
space_simulation.cpp
vec.h
vshader53.glsl
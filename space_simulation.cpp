#include "Angel.h"

const float largeZ = 400;
const float torus_R = 5.0f; //spaceship's torus radius
const float torus_r = 1.5f;
const int torusVertices = 5400; // vertice number to draw 1 tori
const int spaceshipVertices = torusVertices * 2;
const int tetraVertices = 12;
const int checkerboardSize = 2000;
const int blackSquareCount = (checkerboardSize * checkerboardSize) / 2;
const int subdivNum = 5;
const int sphereVertices = 4096 * 3;
const int planetNum = 8;
const int station_scale = 10;
const int planet_scale = 5;

typedef Angel::vec4 point4;
typedef Angel::vec4 color4;

//vertices and normals of ship, front of ship, board, planets, staion and planet's rings
point4 ship_points[spaceshipVertices];
vec3 ship_normals[spaceshipVertices];
point4 ship_front_points[tetraVertices];
vec3 ship_front_normals[tetraVertices];
point4 board_points[blackSquareCount * 6];
vec3 board_normals[blackSquareCount * 6];
point4 planet_points[planetNum][sphereVertices];
vec3 planet_normals[planetNum][sphereVertices];
point4 station_points[sphereVertices];
vec3 station_normals[sphereVertices];
point4 station_front_points[tetraVertices];
vec3 station_front_normals[tetraVertices];
point4 ring_points[planetNum][torusVertices];
vec3 ring_normals[planetNum][torusVertices];

// Model-view and projection matrices uniform location
GLuint ModelView, Projection;
GLuint program;
GLuint vao, vao2, vao3, vao4, vao5;

enum { SHIP_FRONT = 0, STATION_FRONT = 1, SHIP_BACK = 2, MAX_Z = 3 };
enum { RESUME = 0, SINGLE_STEP = 1, PAUSE = 2 };
int currentViewMode = SHIP_FRONT;
int currentMode = RESUME;
bool isPlanet = true; // used in sphere drawing to seperate the planets and the station
float last_time = 0.0f; // used to calculate the delta time
float station_velocity = 0.0f; // rotational speed of the station
float ship_velocity = 2.0f; //

//----------------------------------------------------------------------------
// indices to store which vertex is being added to the points arrays. 
int torus_idx = 0;
int tetra_idx = 0;
int sphere_idx = 0;
int station_idx = 0;
int front_idx = 0;
int ring_idx = 0;
int cur_planet = 0;
//----------------------------------------------------------------------------
// coordinate and vector variables
point4 torus_center = point4(105.0, 0.0, 15.0, 1.0);
point4 station_coord = point4(100.0, 10.0, 10.0, 1.0);
point4 tetra_vertices[4] = {
    point4(0.0, -8.0, 0.0, 1.0),
    point4(-4, 0.0, 4, 1.0),
    point4(4, 0.0, 4, 1.0),
    point4(0, 0.0, -4, 1.0)
};
point4 station_front_vertices[4] = {
    point4(0.0, 8.0, 0.0, 1.0),
    point4(-4, 0.0, 4, 1.0),
    point4(4, 0.0, 4, 1.0),
    point4(0, 0.0, -4, 1.0)
};
color4 planet_materials[][3] = {
    { color4(0.15, 0.15, 0.15, 1.0), color4(0.30, 0.30, 0.30, 1.0), color4(0.40, 0.40, 0.40, 1.0)},
    { color4(0.30, 0.00, 0.00, 1.0), color4(1.00, 0.00, 0.00, 1.0), color4(0.80, 0.20, 0.20, 1.0)},
    { color4(0.00, 0.30, 0.00, 1.0), color4(0.00, 1.00, 0.00, 1.0), color4(0.20, 0.80, 0.20, 1.0)},
    { color4(0.00, 0.00, 0.30, 1.0), color4(0.00, 0.00, 1.00, 1.0), color4(0.20, 0.20, 0.80, 1.0)},
    { color4(0.30, 0.30, 0.00, 1.0), color4(1.00, 1.00, 0.00, 1.0), color4(0.80, 0.80, 0.20, 1.0)},
    { color4(0.30, 0.00, 0.30, 1.0), color4(1.00, 0.00, 1.00, 1.0), color4(0.80, 0.20, 0.80, 1.0)},
    { color4(0.00, 0.30, 0.30, 1.0), color4(0.00, 1.00, 1.00, 1.0), color4(0.20, 0.80, 0.80, 1.0)},
    { color4(0.50, 0.50, 0.50, 1.0), color4(1.00, 1.00, 1.00, 1.0), color4(1.00, 1.00, 1.00, 1.0)}
};
vec3 direction = vec3(0.0, -1.0, 0.0);
vec3 z_axis = vec3(0.0, 0.0, 1.0);
GLfloat planet_coords[][4] = {
    {30, 30, 30, 1},
    {30, 170, 15, 1},
    {80, 110, 25, 1},
    {70, 60, 12, 1},
    {90, 150, 13, 1},
    {120, 80, 17, 1},
    {150, 40, 15, 1},
    {160, 170, 22, 1}
};
//----------------------------------------------------------------------------
// convert mat3 to mat4 to apply the transfroms of the surfaces to their vec3 normals
mat3 mat4_to_mat3(const mat4& m) {
    return mat3(
        vec3(m[0].x, m[0].y, m[0].z),
        vec3(m[1].x, m[1].y, m[1].z),
        vec3(m[2].x, m[2].y, m[2].z)
    );
}
//----------------------------------------------------------------------------
void 
create_checkerboard(float xmin, float xmax, float ymin, float ymax, float squareSize) {
    int idx = 0;
    vec3 normal = vec3(0.0, 0.0, 1.0);
    for (float x = xmin; x < xmax; x += squareSize) {
        for (float y = ymin; y < ymax; y += squareSize) {
            // add only black tiles
            if (((int)((x - xmin) / squareSize) + (int)((y - ymin) / squareSize)) % 2 == 0) {
                point4 p0 = point4(x, y, 0.0, 1.0);
                point4 p1 = point4(x + squareSize, y, 0.0, 1.0);
                point4 p2 = point4(x + squareSize, y + squareSize, 0.0, 1.0);
                point4 p3 = point4(x, y + squareSize, 0.0, 1.0);

                board_points[idx] = p0;  board_normals[idx] = normal;  idx++;
                board_points[idx] = p1;  board_normals[idx] = normal;  idx++;
                board_points[idx] = p2;  board_normals[idx] = normal;  idx++;

                board_points[idx] = p0;  board_normals[idx] = normal;  idx++;
                board_points[idx] = p2;  board_normals[idx] = normal;  idx++;
                board_points[idx] = p3;  board_normals[idx] = normal;  idx++;
            }
        }
    }
}
//----------------------------------------------------------------------------
// functions to create tetrahedron for the front of the ship
// and transform it to ship's front, initially
void 
tetra_triangle(int a, int b, int c) {
    ship_front_normals[tetra_idx] = vec3(tetra_vertices[a].x, tetra_vertices[a].y, tetra_vertices[a].z);
    ship_front_points[tetra_idx] = tetra_vertices[a]; tetra_idx++;
    ship_front_normals[tetra_idx] = vec3(tetra_vertices[b].x, tetra_vertices[b].y, tetra_vertices[b].z);
    ship_front_points[tetra_idx] = tetra_vertices[b]; tetra_idx++;
    ship_front_normals[tetra_idx] = vec3(tetra_vertices[c].x, tetra_vertices[c].y, tetra_vertices[c].z);
    ship_front_points[tetra_idx] = tetra_vertices[c]; tetra_idx++;
}
void 
create_tetrahedron() {
    tetra_triangle(0, 1, 2);
    tetra_triangle(0, 2, 3);
    tetra_triangle(0, 3, 1);
    tetra_triangle(1, 3, 2);
}
void 
trasform_tetrahedron(){
    mat4 translation = {
        Translate(torus_center[0], torus_center[1]-torus_R, torus_center[2])
    };
    for (int i = 0; i < tetraVertices; i++) {
        ship_front_points[i] = translation * ship_front_points[i];
        ship_front_normals[i] = normalize(mat4_to_mat3(translation)*ship_front_normals[i]);
    }
}
//----------------------------------------------------------------------------
// creation and transformation of the body of the ship
void
create_torus(int num_major, int num_minor, float R, float r, mat4 rotation) {
    mat4 translation = Translate(torus_center);

    float theta, phi;
    float dtheta = 2.0f * M_PI / num_major;
    float dphi = 2.0f * M_PI / num_minor;

    for (int i = 0; i < num_major; i++) {
        for (int j = 0; j < num_minor; j++) {
            theta = i * dtheta;
            phi = j * dphi;

            point4 p0 = translation * rotation * point4(
                (R + r * cos(phi)) * cos(theta),
                (R + r * cos(phi)) * sin(theta),
                r * sin(phi),
                1.0
            );

            point4 p1 = translation * rotation * point4(
                (R + r * cos(phi)) * cos(theta + dtheta),
                (R + r * cos(phi)) * sin(theta + dtheta),
                r * sin(phi),
                1.0
            );

            point4 p2 = translation * rotation * point4(
                (R + r * cos(phi + dphi)) * cos(theta),
                (R + r * cos(phi + dphi)) * sin(theta),
                r * sin(phi + dphi),
                1.0
            );

            point4 p3 = translation * rotation * point4(
                (R + r * cos(phi + dphi)) * cos(theta + dtheta),
                (R + r * cos(phi + dphi)) * sin(theta + dtheta),
                r * sin(phi + dphi),
                1.0
            );

            // first triangle
            // normals are the vectors from the center of the torus to the surfaces
            ship_normals[torus_idx] = vec3(p0.x - torus_center.x, p0.y - torus_center.y, p0.z - torus_center.z);   
            ship_points[torus_idx] = p0;  torus_idx++;
            ship_normals[torus_idx] = vec3(p1.x - torus_center.x, p1.y - torus_center.y, p1.z - torus_center.z);   
            ship_points[torus_idx] = p1;  torus_idx++;
            ship_normals[torus_idx] = vec3(p2.x - torus_center.x, p2.y - torus_center.y, p2.z - torus_center.z);   
            ship_points[torus_idx] = p2;  torus_idx++;

            // second triangle
            ship_normals[torus_idx] = vec3(p2.x - torus_center.x, p2.y - torus_center.y, p2.z - torus_center.z);  
            ship_points[torus_idx] = p2;  torus_idx++;
            ship_normals[torus_idx] = vec3(p1.x - torus_center.x, p1.y - torus_center.y, p1.z - torus_center.z);  
            ship_points[torus_idx] = p1;  torus_idx++;
            ship_normals[torus_idx] = vec3(p3.x - torus_center.x, p3.y - torus_center.y, p3.z - torus_center.z);   
            ship_points[torus_idx] = p3;  torus_idx++;
        }
    }
}
//----------------------------------------------------------------------------
// creation and initial transformation of the rings around the planets
void 
create_ring(int num_major, int num_minor){
    mat4 translation = Translate(planet_coords[cur_planet][0], planet_coords[cur_planet][1],planet_coords[cur_planet][2]);

    float R = planet_scale * 1.5;
    float r = planet_scale * 0.2;
    float theta, phi;
    float dtheta = 2.0f * M_PI / num_major;
    float dphi = 2.0f * M_PI / num_minor;

    for (int i = 0; i < num_major; i++) {
        for (int j = 0; j < num_minor; j++) {
            theta = i * dtheta;
            phi = j * dphi;

            point4 p0 = translation * point4(
                (R + r * cos(phi)) * cos(theta),
                (R + r * cos(phi)) * sin(theta),
                r * 0.2 * sin(phi),
                1.0
            );

            point4 p1 = translation * point4(
                (R + r * cos(phi)) * cos(theta + dtheta),
                (R + r * cos(phi)) * sin(theta + dtheta),
                r * 0.2 * sin(phi),
                1.0
            );

            point4 p2 = translation * point4(
                (R + r * cos(phi + dphi)) * cos(theta),
                (R + r * cos(phi + dphi)) * sin(theta),
                r * 0.2 * sin(phi + dphi),
                1.0
            );

            point4 p3 = translation * point4(
                (R + r * cos(phi + dphi)) * cos(theta + dtheta),
                (R + r * cos(phi + dphi)) * sin(theta + dtheta),
                r * 0.2 * sin(phi + dphi),
                1.0
            );

            // first triangle
            // normals are the vectors from the center of the planets to the surfaces
            ring_normals[cur_planet][ring_idx] = vec3(p0.x - planet_coords[cur_planet][0], 
                p0.y - planet_coords[cur_planet][1], p0.z - planet_coords[cur_planet][2]);
            ring_points[cur_planet][ring_idx] = p0;  ring_idx++;

            ring_normals[cur_planet][ring_idx] = vec3(p1.x - planet_coords[cur_planet][0], 
                p1.y - planet_coords[cur_planet][1], p1.z - planet_coords[cur_planet][2]);
            ring_points[cur_planet][ring_idx] = p1;  ring_idx++;

            ring_normals[cur_planet][ring_idx] = vec3(p2.x - planet_coords[cur_planet][0],
                p2.y - planet_coords[cur_planet][1], p2.z - planet_coords[cur_planet][2]);
            ring_points[cur_planet][ring_idx] = p2;  ring_idx++;

            // second triangle
            ring_normals[cur_planet][ring_idx] = vec3(p2.x - planet_coords[cur_planet][0],
                p2.y - planet_coords[cur_planet][1], p2.z - planet_coords[cur_planet][2]);
            ring_points[cur_planet][ring_idx] = p2;  ring_idx++;

            ring_normals[cur_planet][ring_idx] = vec3(p1.x - planet_coords[cur_planet][0],
                p1.y - planet_coords[cur_planet][1], p1.z - planet_coords[cur_planet][2]);
            ring_points[cur_planet][ring_idx] = p1;  ring_idx++;

            ring_normals[cur_planet][ring_idx] = vec3(p3.x - planet_coords[cur_planet][0],
                p3.y - planet_coords[cur_planet][1], p3.z - planet_coords[cur_planet][2]);
            ring_points[cur_planet][ring_idx] = p3;  ring_idx++;
        }
    }
}
//----------------------------------------------------------------------------
// creation and initial transformation of the planets and station.
// spheres are created by rucerisvely subdividing a tetrahedron 
void
triangle(const point4& a, const point4& b, const point4& c)
{
    if (isPlanet) {
        planet_normals[cur_planet][sphere_idx] = vec3(a.x, a.y, a.z);  planet_points[cur_planet][sphere_idx] = a;  sphere_idx++;
        planet_normals[cur_planet][sphere_idx] = vec3(b.x, b.y, b.z);  planet_points[cur_planet][sphere_idx] = b;  sphere_idx++;
        planet_normals[cur_planet][sphere_idx] = vec3(c.x, c.y, c.z);  planet_points[cur_planet][sphere_idx] = c;  sphere_idx++;
    }
    else {
        station_normals[station_idx] = vec3(a.x, a.y, a.z);  station_points[station_idx] = a;  station_idx++;
        station_normals[station_idx] = vec3(b.x, b.y, b.z);  station_points[station_idx] = b;  station_idx++;
        station_normals[station_idx] = vec3(c.x, c.y, c.z);  station_points[station_idx] = c;  station_idx++;
    }
}
point4
unit(const point4& p)
{
    float len = p.x * p.x + p.y * p.y + p.z * p.z;

    point4 t;
    if (len > DivideByZeroTolerance) {
        t = p / sqrt(len);
        t.w = 1.0;
    }

    return t;
}
void
divide_triangle(const point4& a, const point4& b,const point4& c, int count)
{
    if (count > 0) {
        point4 v1 = unit(a + b);
        point4 v2 = unit(a + c);
        point4 v3 = unit(b + c);
        divide_triangle(a, v1, v2, count - 1);
        divide_triangle(c, v2, v3, count - 1);
        divide_triangle(b, v3, v1, count - 1);
        divide_triangle(v1, v3, v2, count - 1);
    }
    else {
        triangle(a, b, c);
    }
}
void
sphere_tetrahedron(int count)
{
    point4 v[4] = {
    vec4(0.0, 0.0, 1.0, 1.0),
    vec4(0.0, 0.942809, -0.333333, 1.0),
    vec4(-0.816497, -0.471405, -0.333333, 1.0),
    vec4(0.816497, -0.471405, -0.333333, 1.0)
    };

    divide_triangle(v[0], v[1], v[2], count);
    divide_triangle(v[3], v[2], v[1], count);
    divide_triangle(v[0], v[3], v[1], count);
    divide_triangle(v[0], v[2], v[3], count);
}
void 
transfrom_sphere() {
    if (isPlanet) {
        point4 translationVector = point4(
            planet_coords[cur_planet][0],
            planet_coords[cur_planet][1],
            planet_coords[cur_planet][2],
            1.0
        );

        mat4 scaleMatrix = Scale(planet_scale, planet_scale, planet_scale);
        mat4 translation = Translate(translationVector.x, translationVector.y, translationVector.z);

        for (int i = 0; i < sphereVertices; i++) {
            planet_points[cur_planet][i] = translation * scaleMatrix * planet_points[cur_planet][i];
        }
    }
    else {
        point4 translationVector = point4(
            station_coord[0],
            station_coord[1],
            station_coord[2],
            1.0
        );

        mat4 scaleMatrix = Scale(station_scale, station_scale, station_scale);
        mat4 translation = Translate(translationVector.x, translationVector.y, translationVector.z);

        for (int i = 0; i < sphereVertices; i++) {
            station_points[i] = translation * scaleMatrix * station_points[i];
        }
    }
}
//----------------------------------------------------------------------------
// creation and initial transformation of the ship's front tetrahedron
void
ship_front_triangle(int a, int b, int c)
{
    station_front_normals[front_idx] = vec3(station_front_vertices[a].x, station_front_vertices[a].y, station_front_vertices[a].z); 
    station_front_points[front_idx] = station_front_vertices[a]; front_idx++;
    station_front_normals[front_idx] = vec3(station_front_vertices[b].x, station_front_vertices[b].y, station_front_vertices[b].z);
    station_front_points[front_idx] = station_front_vertices[b]; front_idx++;
    station_front_normals[front_idx] = vec3(station_front_vertices[c].x, station_front_vertices[c].y, station_front_vertices[c].z);
    station_front_points[front_idx] = station_front_vertices[c]; front_idx++;
}
void
create_ship_front()
{
    ship_front_triangle(0, 1, 2);
    ship_front_triangle(0, 2, 3);
    ship_front_triangle(0, 3, 1);
    ship_front_triangle(1, 3, 2);
}
void
transform_ship_front() {
    point4 translationVector = point4(
        station_coord[0],
        station_coord[1] + station_scale,
        station_coord[2],
        1.0
    );

    mat4 translation = Translate(translationVector.x, translationVector.y, translationVector.z);
    for (int i = 0; i < tetraVertices; i++) {
        station_front_points[i] = translation * station_front_points[i];
    }
}
//----------------------------------------------------------------------------
// used to change the color of vertex array object each time a draw is called
void
changeColor(color4 m_ambient, color4 m_diffuse, color4 m_specular, float m_shininess) {
    // light source is created in a random position
    point4 light_position = point4(100.0, 100.0, 100.0, 1.0);
    color4 light_ambient(0.2, 0.2, 0.2, 1.0);
    color4 light_diffuse(1.0, 1.0, 1.0, 1.0);
    color4 light_specular(1.0, 1.0, 1.0, 1.0);

    color4 ambient_product = light_ambient * m_ambient;
    color4 diffuse_product = light_diffuse * m_diffuse;
    color4 specular_product = light_specular * m_specular;

    glUniform4fv(glGetUniformLocation(program, "AmbientProduct"), 1, ambient_product);
    glUniform4fv(glGetUniformLocation(program, "DiffuseProduct"), 1, diffuse_product);
    glUniform4fv(glGetUniformLocation(program, "SpecularProduct"), 1, specular_product);

    glUniform4fv(glGetUniformLocation(program, "LightPosition"), 1, light_position);

    glUniform1f(glGetUniformLocation(program, "Shininess"), m_shininess);
}
//----------------------------------------------------------------------------
// used to rotate the station with a constant speed, around z axis 
void
rotate_station(float delta_time) {

    mat4 translation = {
        Translate(-station_coord[0], -station_coord[1], -station_coord[2])
    };

    mat4 rotation = {
        RotateZ(station_velocity * delta_time)
    };
    mat4 translation_back = {
        Translate(station_coord[0], station_coord[1], station_coord[2])
    };

    mat4 affine_matrix = translation_back * rotation * translation;

    for (int i = 0; i < tetraVertices; i++) {
        station_front_points[i] = affine_matrix * station_front_points[i];
        station_front_normals[i] = normalize(mat4_to_mat3(affine_matrix) * station_front_normals[i]);
    }
    for (int i = 0; i < sphereVertices; i++) {
        station_points[i] = affine_matrix * station_points[i];
        station_normals[i] = normalize(mat4_to_mat3(affine_matrix) * station_normals[i]);
    }
    glBindVertexArray(vao4);
    glBindBuffer(GL_ARRAY_BUFFER, vao4);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(station_points), station_points);
    glBufferSubData(GL_ARRAY_BUFFER, sizeof(station_points), sizeof(station_front_points), station_front_points);
    glBufferSubData(GL_ARRAY_BUFFER, sizeof(station_points) + sizeof(station_front_points), sizeof(station_normals), station_normals);
    glBufferSubData(GL_ARRAY_BUFFER, sizeof(station_points) + sizeof(station_front_points) + sizeof(station_normals),
        sizeof(station_front_normals), station_front_normals);
}
//----------------------------------------------------------------------------
// used to move the spaceship on x-y plane with a constant speed
void
ship_movement(float delta_time) {
    float move = ship_velocity * delta_time;
    mat4 translation = {
        Translate(direction[0] * move, direction[1] * move, direction[2])
    };

    torus_center = translation * torus_center;
    for (int i = 0; i < spaceshipVertices; i++){
        ship_points[i] = translation * ship_points[i];
    }
    for (int i = 0; i < tetraVertices; i++) {
        ship_front_points[i] = translation * ship_front_points[i];
    }
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vao);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(ship_points), ship_points);
    glBufferSubData(GL_ARRAY_BUFFER, sizeof(ship_points), sizeof(ship_front_points), ship_front_points);
    glBufferSubData(GL_ARRAY_BUFFER, sizeof(ship_points) + sizeof(ship_front_points), sizeof(ship_normals), ship_normals);
    glBufferSubData(GL_ARRAY_BUFFER, sizeof(ship_points) + sizeof(ship_front_points) + sizeof(ship_normals),
        sizeof(ship_front_normals), ship_front_normals);
}
//----------------------------------------------------------------------------
void
idle() {
    int current_time = glutGet(GLUT_ELAPSED_TIME);
    float delta_time = (current_time - last_time) / 1000.0f;
    last_time = current_time;
    rotate_station(delta_time);
    ship_movement(delta_time);
    
    glutPostRedisplay();
}
//----------------------------------------------------------------------------
void
init()
{
    create_torus(30, 30, torus_R, torus_r, RotateX(0.0)); // ship body
    create_torus(30, 30, torus_R, torus_r, RotateX(90.0)); //ship body
    create_tetrahedron(); //ship's front tetrahedron
    trasform_tetrahedron(); // inital transformation of the front of the ship
    create_checkerboard(-2500.0f, 2500.0f, -2500.0f, 2500.0f, 5.0f); // create the ground as checkerboard
    // create planets and their rings
    for (int i = 0; i < planetNum; i++){
        sphere_tetrahedron(subdivNum);
        transfrom_sphere();
        create_ring(40,10);
        cur_planet++;
        sphere_idx = 0;
        ring_idx = 0;
    }
    isPlanet = false; 
    sphere_tetrahedron(subdivNum); // sphere creation for station
    transfrom_sphere(); // inital transformation of the station
    create_ship_front(); 
    transform_ship_front(); // initial transformation of the front of the station


    // Create a vertex array object
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    // Create and initialize a buffer object
    GLuint buffer;
    glGenBuffers(1, &buffer);
    glBindBuffer(GL_ARRAY_BUFFER, buffer);
    glBufferData(GL_ARRAY_BUFFER, sizeof(ship_points) + sizeof(ship_normals)
        + sizeof(ship_front_points) + sizeof(ship_front_normals), NULL, GL_STATIC_DRAW);

    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(ship_points), ship_points);
    glBufferSubData(GL_ARRAY_BUFFER, sizeof(ship_points), sizeof(ship_front_points), ship_front_points);
    glBufferSubData(GL_ARRAY_BUFFER, sizeof(ship_points) + sizeof(ship_front_points), sizeof(ship_normals), ship_normals);
    glBufferSubData(GL_ARRAY_BUFFER, sizeof(ship_points) + sizeof(ship_front_points) + sizeof(ship_normals), sizeof(ship_front_normals), ship_front_normals);

    // Load shaders and use the resulting shader program
    program = InitShader("vshader53.glsl", "fshader53.glsl");
    glUseProgram(program);

    // set up vertex arrays
    GLuint vPosition = glGetAttribLocation(program, "vPosition");
    glEnableVertexAttribArray(vPosition);
    glVertexAttribPointer(vPosition, 4, GL_FLOAT, GL_FALSE, 0,
        BUFFER_OFFSET(0));

    GLuint vNormal = glGetAttribLocation(program, "vNormal");
    glEnableVertexAttribArray(vNormal);
    glVertexAttribPointer(vNormal, 3, GL_FLOAT, GL_FALSE, 0,
        BUFFER_OFFSET(sizeof(ship_points) + sizeof(ship_front_points)));

    changeColor(color4(0.633, 0.727811, 0.633, 1.0),
        color4(0.07568, 0.61424, 0.07568, 1.0),
        color4(0.0215, 0.1745, 0.0215, 1.0),
        960.8f);

    // Retrieve transformation uniform variable locations
    ModelView = glGetUniformLocation(program, "ModelView");
    Projection = glGetUniformLocation(program, "Projection");

    //-------------------------------------------------
    glGenVertexArrays(1, &vao2);
    glBindVertexArray(vao2);

    GLuint buffer2;
    glGenBuffers(1, &buffer2);
    glBindBuffer(GL_ARRAY_BUFFER, buffer2);
    glBufferData(GL_ARRAY_BUFFER, sizeof(board_points) + sizeof(board_normals),
        NULL, GL_STATIC_DRAW);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(board_points), board_points);
    glBufferSubData(GL_ARRAY_BUFFER, sizeof(board_points),
        sizeof(board_normals), board_normals);

    vPosition = glGetAttribLocation(program, "vPosition");
    glEnableVertexAttribArray(vPosition);
    glVertexAttribPointer(vPosition, 4, GL_FLOAT, GL_FALSE, 0,
        BUFFER_OFFSET(0));

    vNormal = glGetAttribLocation(program, "vNormal");
    glEnableVertexAttribArray(vNormal);
    glVertexAttribPointer(vNormal, 3, GL_FLOAT, GL_FALSE, 0,
        BUFFER_OFFSET(sizeof(board_points)));

    //-------------------------------------------------
    glGenVertexArrays(1, &vao3);
    glBindVertexArray(vao3);

    GLuint buffer3;
    glGenBuffers(1, &buffer3);
    glBindBuffer(GL_ARRAY_BUFFER, buffer3);
    glBufferData(GL_ARRAY_BUFFER, planetNum * sizeof(planet_points[0]) + planetNum * sizeof(planet_normals[0]),
        NULL, GL_STATIC_DRAW);
    glBufferSubData(GL_ARRAY_BUFFER, 0, planetNum * sizeof(planet_points[0]), planet_points);
    glBufferSubData(GL_ARRAY_BUFFER, planetNum * sizeof(planet_points[0]),
        planetNum * sizeof(planet_normals[0]), planet_normals);

    vPosition = glGetAttribLocation(program, "vPosition");
    glEnableVertexAttribArray(vPosition);
    glVertexAttribPointer(vPosition, 4, GL_FLOAT, GL_FALSE, 0,
        BUFFER_OFFSET(0));

    vNormal = glGetAttribLocation(program, "vNormal");
    glEnableVertexAttribArray(vNormal);
    glVertexAttribPointer(vNormal, 3, GL_FLOAT, GL_FALSE, 0,
        BUFFER_OFFSET(planetNum * sizeof(planet_points[0])));

    //-------------------------------------------------
    glGenVertexArrays(1, &vao4);
    glBindVertexArray(vao4);

    GLuint buffer4;
    glGenBuffers(1, &buffer4);
    glBindBuffer(GL_ARRAY_BUFFER, buffer4);
    glBufferData(GL_ARRAY_BUFFER, sizeof(station_points) + sizeof(station_front_points)
        + sizeof(station_normals) + sizeof(station_front_normals),NULL, GL_STATIC_DRAW);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(station_points), station_points);
    glBufferSubData(GL_ARRAY_BUFFER, sizeof(station_points), sizeof(station_front_points), station_front_points);
    glBufferSubData(GL_ARRAY_BUFFER, sizeof(station_points) + sizeof(station_front_points), sizeof(station_normals), station_normals);
    glBufferSubData(GL_ARRAY_BUFFER, sizeof(station_points) + sizeof(station_front_points) + sizeof(station_normals),
        sizeof(station_front_normals), station_front_normals);

    vPosition = glGetAttribLocation(program, "vPosition");
    glEnableVertexAttribArray(vPosition);
    glVertexAttribPointer(vPosition, 4, GL_FLOAT, GL_FALSE, 0,
        BUFFER_OFFSET(0));

    vNormal = glGetAttribLocation(program, "vNormal");
    glEnableVertexAttribArray(vNormal);
    glVertexAttribPointer(vNormal, 3, GL_FLOAT, GL_FALSE, 0,
        BUFFER_OFFSET( sizeof(station_points) + sizeof(station_front_points)));

    //-------------------------------
    glGenVertexArrays(1, &vao5);
    glBindVertexArray(vao5);

    GLuint buffer5;
    glGenBuffers(1, &buffer5);
    glBindBuffer(GL_ARRAY_BUFFER, buffer5);
    glBufferData(GL_ARRAY_BUFFER, planetNum * sizeof(ring_points[0]) + planetNum * sizeof(ring_normals[0]),
        NULL, GL_STATIC_DRAW);
    glBufferSubData(GL_ARRAY_BUFFER, 0, planetNum * sizeof(ring_points[0]), ring_points);
    glBufferSubData(GL_ARRAY_BUFFER, planetNum * sizeof(ring_points[0]),
        planetNum * sizeof(ring_normals[0]), ring_normals);

    vPosition = glGetAttribLocation(program, "vPosition");
    glEnableVertexAttribArray(vPosition);
    glVertexAttribPointer(vPosition, 4, GL_FLOAT, GL_FALSE, 0,
        BUFFER_OFFSET(0));

    vNormal = glGetAttribLocation(program, "vNormal");
    glEnableVertexAttribArray(vNormal);
    glVertexAttribPointer(vNormal, 3, GL_FLOAT, GL_FALSE, 0,
        BUFFER_OFFSET(planetNum * sizeof(ring_points[0])));

    //-------------------------------------------------

    glEnable(GL_DEPTH_TEST);

    glClearColor(0.5, 0.5, 0.5, 1.0);
}
//----------------------------------------------------------------------------
void
display(void)
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    // lookat function's parameters are decided by which view mode is active
    point4 at;
    point4 eye;
    vec4 up;

    switch (currentViewMode){
        case SHIP_FRONT: {
            // camera is directly on the tip of the ship's tetrahedron
            eye = ship_front_points[0];
            at = eye + point4(direction, 0.0);
            up = vec4(0.0, 0.0, 1.0, 0.0);
            break;
        }
        case STATION_FRONT: {
            // camera is directly on the tip of the stations's tetrahedron
            // direction is decided with the vector from station's front to sphere center 
            eye = station_front_points[0];
            vec3 dir = vec3(
                 station_front_points[0].x - station_coord.x,
                 station_front_points[0].y - station_coord.y,
                 station_front_points[0].z - station_coord.z
            );
            at = eye + point4(dir, 0.0);
            up = vec4(0.0, 0.0, 1.0, 0.0);
            break;
        }
        case SHIP_BACK: {
            // camera is located slightly back of the ship and chases it.
            // camera looks at ship's front's above.
            at = point4(ship_front_points[0][0], ship_front_points[0][1], ship_front_points[0][2]+5, 1.0);
            eye = point4(torus_center[0]-25*direction[0], torus_center[1]-25*direction[1], torus_center[2] + 15.0, 1.0);
            up = vec4(0.0, 0.0, 1.0, 0.0);
            break;
        }
        case MAX_Z: {
            at = point4(0.0, 0.0, 0.0, 1.0);
            eye = point4(.0, 0.0, largeZ-1, 1.0);
            up = vec4(0.0, 1.0, 0.0, 0.0);
            break;
        }
        break;
    }

    mat4 model_view = LookAt(eye, at, up);
    glUniformMatrix4fv(ModelView, 1, GL_TRUE, model_view);

    // draw calls for eack vertex array object
    glBindVertexArray(vao);
    changeColor(color4(1.0, 1.0, 1.0, 1.0),
        color4(1.0, 0.5, 0.0, 1.0),
        color4(1.0, 1.0, 1.0, 1.0),
        960.8f);
    glDrawArrays(GL_TRIANGLES, 0, spaceshipVertices);
    glDrawArrays(GL_TRIANGLES, spaceshipVertices, tetraVertices);

    glBindVertexArray(vao2);
    changeColor(color4(0.0, 0.0, 0.0, 1.0),
        color4(0.0, 0.0, 0.0, 1.0),
        color4(0.1, 0.1, 0.1, 1.0),
        50.0f);
    glDrawArrays(GL_TRIANGLES, 0, blackSquareCount*6);

    glBindVertexArray(vao3);
    for (int i = 0; i < planetNum; i++){
        changeColor(planet_materials[i][0], planet_materials[i][1], planet_materials[i][2], 960.8f);
        glDrawArrays(GL_TRIANGLES, sphereVertices * i, sphereVertices);
    }
    
    glBindVertexArray(vao4);
    changeColor(color4(0.15, 0.15, 0.15, 1.0),
        color4(0.30, 0.30, 0.30, 1.0),
        color4(0.40, 0.40, 0.40, 1.0),
        10.0f);
    glDrawArrays(GL_TRIANGLES, 0, sphereVertices);
    changeColor((0.1, 0.0, 0.1, 1.0),
        color4(0.4, 0.0, 0.4, 1.0),
        color4(0.6, 0.3, 0.6, 1.0),
        75.0f);
    glDrawArrays(GL_TRIANGLES, sphereVertices, tetraVertices);

    glBindVertexArray(vao5);
    for (int i = 0; i < planetNum; i++) {
        changeColor(planet_materials[i][0], planet_materials[i][1], planet_materials[i][2], 960.8f);
        glDrawArrays(GL_TRIANGLES, torusVertices * i, torusVertices );
    }

    glutSwapBuffers();

}

//----------------------------------------------------------------------------
void
printAll() {
    vec3 station_direction = normalize(vec3(
        station_front_points[0].x - station_coord.x,
        station_front_points[0].y - station_coord.y,
        station_front_points[0].z - station_coord.z
    ));

    printf("The location of the spaceship is: (%f, %f, %f)\n", torus_center[0], torus_center[1], torus_center[2]);
    printf("The location of the station is: (%f, %f, %f)\n\n", station_coord[0], station_coord[1], station_coord[2]);
    printf("The direction of the spaceship is: (%f, %f, %f)\n", direction[0], direction[1], direction[2]);
    printf("The direction of the station is: (%f, %f, %f)\n\n", station_direction.x, station_direction.y, station_direction.z);
    printf("The movement speed of spaceship is: %f \n", ship_velocity);
    printf("The rotation speed of station is: %f \n\n", station_velocity);
    printf("***************************************\n\n");
}

//----------------------------------------------------------------------------

void
SpecialInput(int key, int x, int y)
{
    // left and right arrow keys rotate 90 
    // to the left or right of the ship on x-y plane 
    switch (key) {
        case GLUT_KEY_LEFT: {
            if (currentViewMode != STATION_FRONT && currentMode == RESUME) {
                direction = normalize(cross(z_axis, direction));
                mat4 translation = {
                    Translate(-torus_center[0], -torus_center[1], -torus_center[2])
                };
                mat4 rotation = {
                    RotateZ(90.0)
                };
                mat4 translation_back = {
                    Translate(torus_center[0], torus_center[1], torus_center[2])
                };
                mat4 affine_matrix = translation_back * rotation * translation;

                for (int i = 0; i < tetraVertices; i++) {
                    ship_front_points[i] = affine_matrix * ship_front_points[i];
                    ship_front_normals[i] = normalize(mat4_to_mat3(affine_matrix) * ship_front_normals[i]);
                }
            }
            break;
        }
        case GLUT_KEY_RIGHT: {
            if (currentViewMode != STATION_FRONT && currentMode == RESUME) {
                direction = normalize(cross(direction, z_axis));
                mat4 translation = {
                    Translate(-torus_center[0], -torus_center[1], -torus_center[2])
                };
                mat4 rotation = {
                    RotateZ(-90.0)
                };
                mat4 translation_back = {
                    Translate(torus_center[0], torus_center[1], torus_center[2])
                };
                mat4 affine_matrix = translation_back * rotation * translation;

                for (int i = 0; i < tetraVertices; i++) {
                    ship_front_points[i] = affine_matrix * ship_front_points[i];
                    ship_front_normals[i] = normalize(mat4_to_mat3(affine_matrix) * ship_front_normals[i]);
                }
            }
            break;
        }
        break;
    }
}

void
keyboard(unsigned char key, int x, int y)
{
    switch (key) {
        case 033: // Escape Key
        case 'q': case 'Q':
            exit(EXIT_SUCCESS);
            break;

        case 'c': {
            currentViewMode = SHIP_FRONT;
            break;
        }
        case 's': {
            currentViewMode = STATION_FRONT;
            break;
        }
        case 't': {
            currentViewMode = SHIP_BACK;
            break;
        }
        case 'w': {
            currentViewMode = MAX_Z;
            break;
        }
        case 'a': {
            if (currentMode == RESUME) {
                if (currentViewMode != STATION_FRONT) {
                    if (ship_velocity >= 0.2f) {
                        ship_velocity -= 0.2f;
                    }
                    else {
                        ship_velocity = 0.0f;
                    }
                }
            }
            break;
        }
        case 'd': {
            if (currentMode == RESUME) {
                if (currentViewMode != STATION_FRONT) {
                    ship_velocity += 0.2f;
                }
            }
            break;
        }
        case 'j': {
            if (currentMode == RESUME) {
                station_velocity += 2.0f;
            }
            break;
        }
        case 'k': {
            if (currentMode == RESUME) {
                station_velocity -= 2.0f;
            }
            break;
        }
        case 'p': {
            if(currentMode == RESUME){
                currentMode = PAUSE;
                glutIdleFunc(NULL);
            }
            else if (currentMode == PAUSE) {
                currentMode = RESUME;
                last_time = glutGet(GLUT_ELAPSED_TIME);
                glutIdleFunc(idle);
            }
            break;
        }
        case 'o': {
            currentMode = SINGLE_STEP;
            ship_movement(1);
            rotate_station(1);
            printAll();
            glutIdleFunc(NULL);
            break;
        }
    break;
    }
    glutPostRedisplay();
}

//----------------------------------------------------------------------------

void
reshape(int width, int height)
{
    glViewport(0, 0, width, height);

    GLfloat aspect = GLfloat(width) / height;

    mat4  projection = Perspective(60.0, aspect, 0.5, largeZ + 1);

    glUniformMatrix4fv(Projection, 1, GL_TRUE, projection);


}

//----------------------------------------------------------------------------

int
main(int argc, char** argv)
{

    glutInit(&argc, argv);

#ifdef __APPLE__
    glutInitDisplayMode(GLUT_3_2_CORE_PROFILE | GLUT_RGBA | GLUT_DEPTH);
#else
    glutInitDisplayMode(GLUT_RGBA | GLUT_DEPTH);
#endif

    glutInitWindowSize(512, 512);
    glutCreateWindow("Sphere");
    glewExperimental = GL_TRUE;
    glewInit();

    init();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(SpecialInput);
    glutIdleFunc(idle);

    glutMainLoop();
    return 0;
}

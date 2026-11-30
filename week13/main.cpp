#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <cmath>
#include <cstdio>
#include <iostream>
#include <string>

const unsigned int WIDTH = 1000;
const unsigned int HEIGHT = 700;
int gWidth = WIDTH;
int gHeight = HEIGHT;

glm::vec3 camPos(0.0f, 0.0f, 3.0f);
glm::vec3 camFront(0.0f, 0.0f, -1.0f);
glm::vec3 camUp(0.0f, 1.0f, 0.0f);

float yaw = -90.0f;
float pitch = 0.0f;
float lastX = WIDTH / 2.0f;
float lastY = HEIGHT / 2.0f;
bool firstMouse = true;

float fov = 45.0f;
const float FOV_MIN = 1.0f;
const float FOV_MAX = 90.0f;

bool invertY = false;

const glm::vec3 lightPresets[] = {
    glm::vec3(1.2f, 1.0f, 2.0f),
    glm::vec3(0.0f, 0.0f, 1.2f),
    glm::vec3(0.4f, 0.4f, 0.8f),
    glm::vec3(0.0f, 0.3f, -3.0f),
    glm::vec3(3.0f, 0.2f, 1.5f)
};
const int LIGHT_PRESET_COUNT = 5;
int lightPreset = 0;
glm::vec3 lightPos = lightPresets[0];
glm::vec3 lightColor(1.0f);
const glm::vec3 lightPos2(-1.6f, 0.6f, 1.4f);
const glm::vec3 lightDirection(-0.2f, -1.0f, -0.3f);

float ambientStrength = 0.1f;
bool orbitOn = false;
bool clampOn = true;
bool wrongNormal = false;
bool gouraudOn = false;
bool lampOn = false;
bool directionalOn = false;
bool colorOn = false;
bool twoLights = false;
bool alignCubes = false;

const char* firstCubeNames[] = { "қалыпты", "бұру + созу", "тек бұру" };
int firstCubeMode = 0;

bool keyWasDown[GLFW_KEY_LAST + 1] = {};

bool keyPressedOnce(GLFWwindow* window, int key)
{
    const bool down = glfwGetKey(window, key) == GLFW_PRESS;
    const bool fired = down && !keyWasDown[key];
    keyWasDown[key] = down;
    return fired;
}

void updateCamFront()
{
    glm::vec3 dir;
    dir.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    dir.y = sin(glm::radians(pitch));
    dir.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    camFront = glm::normalize(dir);
}

void resetCamera()
{
    camPos = glm::vec3(0.0f, 0.0f, 3.0f);
    yaw = -90.0f;
    pitch = 0.0f;
    fov = 45.0f;
    updateCamFront();
}

void printState()
{
    std::cout << "lightPos = (" << lightPos.x << ", " << lightPos.y << ", " << lightPos.z << ")"
              << "   ambient = " << ambientStrength
              << "   max = " << clampOn
              << "   normal = " << (wrongNormal ? "mat3(model)" : "transpose(inverse)")
              << "   shading = " << (gouraudOn ? "Gouraud" : "Phong")
              << "   куб = " << firstCubeNames[firstCubeMode]
              << "   directional = " << directionalOn
              << "   color = " << colorOn
              << "   twoLights = " << twoLights << std::endl;
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    if (width == 0 || height == 0) {
        return;
    }
    gWidth = width;
    gHeight = height;
    glViewport(0, 0, width, height);
}

void mouse_callback(GLFWwindow* window, double xpos, double ypos)
{
    if (firstMouse) {
        lastX = (float)xpos;
        lastY = (float)ypos;
        firstMouse = false;
    }

    float xoffset = (float)xpos - lastX;
    float yoffset = lastY - (float)ypos;
    if (invertY) {
        yoffset = -yoffset;
    }
    lastX = (float)xpos;
    lastY = (float)ypos;

    const float sensitivity = 0.1f;
    yaw += xoffset * sensitivity;
    pitch += yoffset * sensitivity;

    if (pitch > 89.0f) pitch = 89.0f;
    if (pitch < -89.0f) pitch = -89.0f;
    if (yaw > 360.0f) yaw -= 360.0f;
    if (yaw < -360.0f) yaw += 360.0f;

    updateCamFront();
}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
    fov -= (float)yoffset;
    if (fov < FOV_MIN) fov = FOV_MIN;
    if (fov > FOV_MAX) fov = FOV_MAX;
}

void processInput(GLFWwindow* window, float dt)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, true);
    }

    float camSpeed = 2.5f * dt;
    if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) {
        camSpeed *= 4.0f;
    }

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) camPos += camSpeed * camFront;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) camPos -= camSpeed * camFront;

    const glm::vec3 right = glm::normalize(glm::cross(camFront, camUp));
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) camPos -= camSpeed * right;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) camPos += camSpeed * right;
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) camPos += camSpeed * camUp;
    if (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS) camPos -= camSpeed * camUp;

    if (glfwGetKey(window, GLFW_KEY_O) == GLFW_PRESS) ambientStrength += 0.3f * dt;
    if (glfwGetKey(window, GLFW_KEY_L) == GLFW_PRESS) ambientStrength -= 0.3f * dt;
    if (ambientStrength < 0.0f) ambientStrength = 0.0f;
    if (ambientStrength > 0.5f) ambientStrength = 0.5f;

    if (keyPressedOnce(window, GLFW_KEY_M)) {
        orbitOn = !orbitOn;
        lightPos = lightPresets[lightPreset];
    }
    if (keyPressedOnce(window, GLFW_KEY_K)) {
        lightPreset = (lightPreset + 1) % LIGHT_PRESET_COUNT;
        lightPos = lightPresets[lightPreset];
        orbitOn = false;
    }
    if (keyPressedOnce(window, GLFW_KEY_N)) clampOn = !clampOn;
    if (keyPressedOnce(window, GLFW_KEY_X)) wrongNormal = !wrongNormal;
    if (keyPressedOnce(window, GLFW_KEY_H)) firstCubeMode = (firstCubeMode + 1) % 3;
    if (keyPressedOnce(window, GLFW_KEY_G)) gouraudOn = !gouraudOn;
    if (keyPressedOnce(window, GLFW_KEY_B)) lampOn = !lampOn;
    if (keyPressedOnce(window, GLFW_KEY_T)) directionalOn = !directionalOn;
    if (keyPressedOnce(window, GLFW_KEY_C)) colorOn = !colorOn;
    if (keyPressedOnce(window, GLFW_KEY_V)) twoLights = !twoLights;
    if (keyPressedOnce(window, GLFW_KEY_Z)) alignCubes = !alignCubes;
    if (keyPressedOnce(window, GLFW_KEY_I)) invertY = !invertY;
    if (keyPressedOnce(window, GLFW_KEY_P)) printState();

    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS) {
        resetCamera();
    }
}

const char* versionSource = "#version 330 core\n";

const char* lightSource = R"(
uniform vec3 lightPos;
uniform vec3 lightColor;
uniform vec3 lightPos2;
uniform vec3 lightColor2;
uniform vec3 lightDirection;
uniform float ambientStrength;
uniform bool directionalOn;
uniform bool clampOn;

float diffuseFactor(vec3 norm, vec3 lightDir)
{
    float d = dot(norm, lightDir);
    return clampOn ? max(d, 0.0) : d;
}

vec3 calcLight(vec3 pos, vec3 norm)
{
    vec3 lightDir = directionalOn ? normalize(-lightDirection) : normalize(lightPos - pos);
    vec3 lightDir2 = normalize(lightPos2 - pos);

    vec3 ambient = ambientStrength * lightColor;
    vec3 diffuse1 = diffuseFactor(norm, lightDir) * lightColor;
    vec3 diffuse2 = diffuseFactor(norm, lightDir2) * lightColor2;
    return ambient + diffuse1 + diffuse2;
}
)";

const char* phongVertexSource = R"(
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 aTexCoord;
layout (location = 2) in vec3 aNormal;

out vec3 FragPos;
out vec3 Normal;
out vec2 vTexCoord;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat3 normalMatrix;

void main()
{
    FragPos = vec3(model * vec4(aPos, 1.0));
    Normal = normalMatrix * aNormal;
    vTexCoord = aTexCoord;
    gl_Position = projection * view * vec4(FragPos, 1.0);
}
)";

const char* phongFragmentSource = R"(
in vec3 FragPos;
in vec3 Normal;
in vec2 vTexCoord;
out vec4 FragColor;

uniform sampler2D ourTexture;

void main()
{
    vec3 norm = normalize(Normal);
    FragColor = vec4(calcLight(FragPos, norm), 1.0) * texture(ourTexture, vTexCoord);
}
)";

const char* gouraudVertexSource = R"(
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 aTexCoord;
layout (location = 2) in vec3 aNormal;

out vec3 LightResult;
out vec2 vTexCoord;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat3 normalMatrix;

void main()
{
    vec3 FragPos = vec3(model * vec4(aPos, 1.0));
    vec3 norm = normalize(normalMatrix * aNormal);
    LightResult = calcLight(FragPos, norm);
    vTexCoord = aTexCoord;
    gl_Position = projection * view * vec4(FragPos, 1.0);
}
)";

const char* gouraudFragmentSource = R"(
in vec3 LightResult;
in vec2 vTexCoord;
out vec4 FragColor;

uniform sampler2D ourTexture;

void main()
{
    FragColor = vec4(LightResult, 1.0) * texture(ourTexture, vTexCoord);
}
)";

const char* lampVertexSource = R"(
layout (location = 0) in vec3 aPos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    gl_Position = projection * view * model * vec4(aPos, 1.0);
}
)";

const char* lampFragmentSource = R"(
out vec4 FragColor;

uniform vec3 lampColor;

void main()
{
    FragColor = vec4(lampColor, 1.0);
}
)";

bool compileShader(unsigned int shader)
{
    glCompileShader(shader);

    int ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        std::cerr << "Shader қатесі: " << log << '\n';
    }

    return ok != 0;
}

unsigned int createProgram(const char* vertexBody, const char* fragmentBody)
{
    const char* vertexParts[] = { versionSource, lightSource, vertexBody };
    const char* fragmentParts[] = { versionSource, lightSource, fragmentBody };

    unsigned int vs = glCreateShader(GL_VERTEX_SHADER);
    unsigned int fs = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(vs, 3, vertexParts, nullptr);
    glShaderSource(fs, 3, fragmentParts, nullptr);
    if (!compileShader(vs) || !compileShader(fs)) {
        return 0;
    }

    unsigned int program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);
    glDeleteShader(vs);
    glDeleteShader(fs);

    int linked = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (!linked) {
        std::cerr << "Shader program link қатесі\n";
        return 0;
    }
    return program;
}

void setMat4(unsigned int program, const char* name, const glm::mat4& value)
{
    glUniformMatrix4fv(glGetUniformLocation(program, name), 1, GL_FALSE, glm::value_ptr(value));
}

void setMat3(unsigned int program, const char* name, const glm::mat3& value)
{
    glUniformMatrix3fv(glGetUniformLocation(program, name), 1, GL_FALSE, glm::value_ptr(value));
}

void setVec3(unsigned int program, const char* name, const glm::vec3& value)
{
    glUniform3fv(glGetUniformLocation(program, name), 1, glm::value_ptr(value));
}

void setFloat(unsigned int program, const char* name, float value)
{
    glUniform1f(glGetUniformLocation(program, name), value);
}

void setInt(unsigned int program, const char* name, int value)
{
    glUniform1i(glGetUniformLocation(program, name), value);
}

unsigned int loadTexture(const char* path, bool mipmaps = true)
{
    unsigned int id;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    stbi_set_flip_vertically_on_load(true);

    int w, h, n;
    unsigned char* data = stbi_load(path, &w, &h, &n, 0);
    if (data) {
        GLenum fmt = (n == 4) ? GL_RGBA : GL_RGB;
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, fmt, w, h, 0, fmt, GL_UNSIGNED_BYTE, data);
        if (mipmaps) {
            glGenerateMipmap(GL_TEXTURE_2D);
        }
        std::cout << path << "  " << w << "x" << h << "  арна: " << n << std::endl;
    } else {
        std::cerr << "Сурет жүктелмеді: " << path << std::endl;
    }
    stbi_image_free(data);
    return id;
}

const float vertices[] = {
     -0.5f,  -0.5f,   0.5f,   0.0f,   0.0f,   0.0f,   0.0f,   1.0f,
      0.5f,  -0.5f,   0.5f,   1.0f,   0.0f,   0.0f,   0.0f,   1.0f,
      0.5f,   0.5f,   0.5f,   1.0f,   1.0f,   0.0f,   0.0f,   1.0f,
      0.5f,   0.5f,   0.5f,   1.0f,   1.0f,   0.0f,   0.0f,   1.0f,
     -0.5f,   0.5f,   0.5f,   0.0f,   1.0f,   0.0f,   0.0f,   1.0f,
     -0.5f,  -0.5f,   0.5f,   0.0f,   0.0f,   0.0f,   0.0f,   1.0f,

     -0.5f,  -0.5f,  -0.5f,   1.0f,   0.0f,   0.0f,   0.0f,  -1.0f,
      0.5f,   0.5f,  -0.5f,   0.0f,   1.0f,   0.0f,   0.0f,  -1.0f,
      0.5f,  -0.5f,  -0.5f,   0.0f,   0.0f,   0.0f,   0.0f,  -1.0f,
      0.5f,   0.5f,  -0.5f,   0.0f,   1.0f,   0.0f,   0.0f,  -1.0f,
     -0.5f,  -0.5f,  -0.5f,   1.0f,   0.0f,   0.0f,   0.0f,  -1.0f,
     -0.5f,   0.5f,  -0.5f,   1.0f,   1.0f,   0.0f,   0.0f,  -1.0f,

     -0.5f,   0.5f,   0.5f,   1.0f,   1.0f,  -1.0f,   0.0f,   0.0f,
     -0.5f,   0.5f,  -0.5f,   0.0f,   1.0f,  -1.0f,   0.0f,   0.0f,
     -0.5f,  -0.5f,  -0.5f,   0.0f,   0.0f,  -1.0f,   0.0f,   0.0f,
     -0.5f,  -0.5f,  -0.5f,   0.0f,   0.0f,  -1.0f,   0.0f,   0.0f,
     -0.5f,  -0.5f,   0.5f,   1.0f,   0.0f,  -1.0f,   0.0f,   0.0f,
     -0.5f,   0.5f,   0.5f,   1.0f,   1.0f,  -1.0f,   0.0f,   0.0f,

      0.5f,   0.5f,   0.5f,   0.0f,   1.0f,   1.0f,   0.0f,   0.0f,
      0.5f,  -0.5f,  -0.5f,   1.0f,   0.0f,   1.0f,   0.0f,   0.0f,
      0.5f,   0.5f,  -0.5f,   1.0f,   1.0f,   1.0f,   0.0f,   0.0f,
      0.5f,  -0.5f,  -0.5f,   1.0f,   0.0f,   1.0f,   0.0f,   0.0f,
      0.5f,   0.5f,   0.5f,   0.0f,   1.0f,   1.0f,   0.0f,   0.0f,
      0.5f,  -0.5f,   0.5f,   0.0f,   0.0f,   1.0f,   0.0f,   0.0f,

     -0.5f,   0.5f,  -0.5f,   0.0f,   1.0f,   0.0f,   1.0f,   0.0f,
      0.5f,   0.5f,   0.5f,   1.0f,   0.0f,   0.0f,   1.0f,   0.0f,
      0.5f,   0.5f,  -0.5f,   1.0f,   1.0f,   0.0f,   1.0f,   0.0f,
      0.5f,   0.5f,   0.5f,   1.0f,   0.0f,   0.0f,   1.0f,   0.0f,
     -0.5f,   0.5f,  -0.5f,   0.0f,   1.0f,   0.0f,   1.0f,   0.0f,
     -0.5f,   0.5f,   0.5f,   0.0f,   0.0f,   0.0f,   1.0f,   0.0f,

     -0.5f,  -0.5f,  -0.5f,   0.0f,   0.0f,   0.0f,  -1.0f,   0.0f,
      0.5f,  -0.5f,  -0.5f,   1.0f,   0.0f,   0.0f,  -1.0f,   0.0f,
      0.5f,  -0.5f,   0.5f,   1.0f,   1.0f,   0.0f,  -1.0f,   0.0f,
      0.5f,  -0.5f,   0.5f,   1.0f,   1.0f,   0.0f,  -1.0f,   0.0f,
     -0.5f,  -0.5f,   0.5f,   0.0f,   1.0f,   0.0f,  -1.0f,   0.0f,
     -0.5f,  -0.5f,  -0.5f,   0.0f,   0.0f,   0.0f,  -1.0f,   0.0f
};

int main()
{
    if (!glfwInit()) {
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(WIDTH, HEIGHT, "Week 13 - Lighting basics", nullptr, nullptr);
    if (!window) {
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    if (!gladLoadGL((GLADloadfunc)glfwGetProcAddress)) {
        glfwTerminate();
        return -1;
    }

    glfwGetFramebufferSize(window, &gWidth, &gHeight);
    glViewport(0, 0, gWidth, gHeight);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);

    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);

    unsigned int vao;
    unsigned int vbo;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(5 * sizeof(float)));
    glEnableVertexAttribArray(2);

    unsigned int phongProgram = createProgram(phongVertexSource, phongFragmentSource);
    unsigned int gouraudProgram = createProgram(gouraudVertexSource, gouraudFragmentSource);
    unsigned int lampProgram = createProgram(lampVertexSource, lampFragmentSource);
    if (!phongProgram || !gouraudProgram || !lampProgram) {
        glfwTerminate();
        return -1;
    }

    std::string path = std::string(ASSET_DIR) + "/container.png";
    unsigned int texture = loadTexture(path.c_str());

    const glm::vec3 cubePositions[] = {
        glm::vec3( 0.0f,  0.0f,   0.0f),
        glm::vec3( 2.2f,  1.2f,  -4.0f),
        glm::vec3(-2.6f, -0.8f,  -3.5f),
        glm::vec3(-1.5f,  2.5f,  -6.0f),
        glm::vec3( 3.0f, -1.5f,  -7.5f),
    };
    const int cubeCount = sizeof(cubePositions) / sizeof(cubePositions[0]);

    float lastFrame = float(glfwGetTime());
    while (!glfwWindowShouldClose(window)) {
        const float now = float(glfwGetTime());
        const float dt = now - lastFrame;
        lastFrame = now;

        processInput(window, dt);

        lightColor = glm::vec3(1.0f);
        glm::vec3 lightColor2(0.0f);
        if (orbitOn) {
            lightPos = glm::vec3(1.5f * sin(now), 1.0f, 1.5f * cos(now));
        }
        if (colorOn) {
            lightColor = glm::vec3(sin(now * 2.0f) * 0.5f + 0.5f,
                                   sin(now * 0.7f) * 0.5f + 0.5f,
                                   sin(now * 1.3f) * 0.5f + 0.5f);
        }
        if (twoLights) {
            lightColor = glm::vec3(1.0f, 0.15f, 0.15f);
            lightColor2 = glm::vec3(0.15f, 0.25f, 1.0f);
        }

        char buf[256];
        snprintf(buf, sizeof(buf), "Week 13 | %s | ambient=%.2f%s%s%s%s%s%s | fov=%.1f",
                 gouraudOn ? "Gouraud" : "Phong", ambientStrength,
                 orbitOn ? " [orbit]" : "",
                 clampOn ? "" : " [no max]",
                 wrongNormal ? " [mat3(model)]" : "",
                 directionalOn ? " [directional]" : "",
                 colorOn ? " [color]" : "",
                 twoLights ? " [two lights]" : "",
                 fov);
        glfwSetWindowTitle(window, buf);

        glClearColor(.075f, .09f, .14f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        const glm::mat4 view = glm::lookAt(camPos, camPos + camFront, camUp);
        const glm::mat4 projection = glm::perspective(
            glm::radians(fov), (float)gWidth / (float)gHeight, 0.1f, 100.0f);

        const unsigned int program = gouraudOn ? gouraudProgram : phongProgram;
        glUseProgram(program);
        setMat4(program, "view", view);
        setMat4(program, "projection", projection);
        setInt(program, "ourTexture", 0);
        setVec3(program, "lightPos", lightPos);
        setVec3(program, "lightColor", lightColor);
        setVec3(program, "lightPos2", lightPos2);
        setVec3(program, "lightColor2", lightColor2);
        setVec3(program, "lightDirection", lightDirection);
        setFloat(program, "ambientStrength", ambientStrength);
        setInt(program, "directionalOn", directionalOn);
        setInt(program, "clampOn", clampOn);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture);

        glBindVertexArray(vao);
        for (int i = 0; i < cubeCount; i++) {
            glm::mat4 model(1.0f);
            if (i == 0 && firstCubeMode != 0) {
                if (firstCubeMode == 1) {
                    model = glm::scale(model, glm::vec3(1.0f, 2.5f, 1.0f));
                }
                model = glm::rotate(model, glm::radians(45.0f), glm::vec3(0.0f, 0.0f, 1.0f));
            } else {
                model = glm::translate(model, cubePositions[i]);
                if (!alignCubes) {
                    model = glm::rotate(model, glm::radians(25.0f * i), glm::vec3(1.0f, 0.3f, 0.5f));
                }
            }

            glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(model)));
            if (wrongNormal) {
                normalMatrix = glm::mat3(model);
            }
            setMat4(program, "model", model);
            setMat3(program, "normalMatrix", normalMatrix);
            glDrawArrays(GL_TRIANGLES, 0, 36);
        }

        if (lampOn) {
            glUseProgram(lampProgram);
            setMat4(lampProgram, "view", view);
            setMat4(lampProgram, "projection", projection);
            if (!directionalOn) {
                glm::mat4 lampModel = glm::translate(glm::mat4(1.0f), lightPos);
                lampModel = glm::scale(lampModel, glm::vec3(0.1f));
                setMat4(lampProgram, "model", lampModel);
                setVec3(lampProgram, "lampColor", lightColor);
                glDrawArrays(GL_TRIANGLES, 0, 36);
            }
            if (twoLights) {
                glm::mat4 lampModel = glm::translate(glm::mat4(1.0f), lightPos2);
                lampModel = glm::scale(lampModel, glm::vec3(0.1f));
                setMat4(lampProgram, "model", lampModel);
                setVec3(lampProgram, "lampColor", lightColor2);
                glDrawArrays(GL_TRIANGLES, 0, 36);
            }
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteTextures(1, &texture);
    glDeleteProgram(phongProgram);
    glDeleteProgram(gouraudProgram);
    glDeleteProgram(lampProgram);
    glDeleteBuffers(1, &vbo);
    glDeleteVertexArrays(1, &vao);
    glfwTerminate();
    return 0;
}

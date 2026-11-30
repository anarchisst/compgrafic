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

float blend = 0.5f;
bool autoBlend = false;
bool faceBlend = false;
bool brokenUnits = false;
bool wrongId = false;
bool samplersDirty = false;

const int MODE_MIX = 0;
const int MODE_DECAL = 4;
const int MODE_THREE = 7;
const int MODE_ROTATE = 8;
const int MODE_COUNT = 9;
const char* modeNames[] = {
    "mix(a, b, blend)",
    "a * b",
    "a + b",
    "clamp(a + b)",
    "decal.a",
    "vTexCoord.y",
    "smoothstep",
    "three textures",
    "rotating logo"
};
int mode = MODE_MIX;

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
    std::cout << "mode = " << modeNames[mode]
              << "   blend = " << blend
              << "   auto = " << autoBlend
              << "   faces = " << faceBlend
              << "   brokenUnits = " << brokenUnits
              << "   wrongId = " << wrongId << std::endl;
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

    if (keyPressedOnce(window, GLFW_KEY_B)) autoBlend = !autoBlend;

    if (autoBlend) {
        blend = 0.5f + 0.5f * sin((float)glfwGetTime());
    } else {
        if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) blend += 0.5f * dt;
        if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) blend -= 0.5f * dt;
    }
    if (blend > 1.0f) blend = 1.0f;
    if (blend < 0.0f) blend = 0.0f;

    for (int i = 0; i < MODE_COUNT; i++) {
        if (keyPressedOnce(window, GLFW_KEY_1 + i)) {
            mode = i;
        }
    }
    if (keyPressedOnce(window, GLFW_KEY_F)) faceBlend = !faceBlend;
    if (keyPressedOnce(window, GLFW_KEY_K)) brokenUnits = !brokenUnits;
    if (keyPressedOnce(window, GLFW_KEY_J)) {
        wrongId = !wrongId;
        samplersDirty = true;
    }
    if (keyPressedOnce(window, GLFW_KEY_I)) invertY = !invertY;
    if (keyPressedOnce(window, GLFW_KEY_P)) printState();

    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS) {
        resetCamera();
    }
}

const char* vertexSource = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 aTexCoord;

out vec2 vTexCoord;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    gl_Position = projection * view * model * vec4(aPos, 1.0);
    vTexCoord = aTexCoord;
}
)";

const char* fragmentSource = R"(
#version 330 core
in vec2 vTexCoord;
out vec4 FragColor;

uniform sampler2D texture1;
uniform sampler2D texture2;
uniform sampler2D texture3;
uniform float blend;
uniform float time;
uniform int mode;

void main()
{
    vec4 a = texture(texture1, vTexCoord);
    vec4 b = texture(texture2, vTexCoord);

    if (mode == 0) {
        FragColor = mix(a, b, blend);
    } else if (mode == 1) {
        FragColor = a * b;
    } else if (mode == 2) {
        FragColor = a + b;
    } else if (mode == 3) {
        FragColor = clamp(a + b, 0.0, 1.0);
    } else if (mode == 4) {
        FragColor = mix(a, b, b.a);
    } else if (mode == 5) {
        FragColor = mix(a, b, vTexCoord.y);
    } else if (mode == 6) {
        float t = smoothstep(0.3, 0.7, vTexCoord.y);
        FragColor = mix(a, b, t);
    } else if (mode == 7) {
        vec4 decal = texture(texture3, vTexCoord);
        vec4 surface = mix(a, b, blend);
        FragColor = mix(surface, decal, decal.a);
    } else {
        vec2 c = vTexCoord - 0.5;
        float s = sin(time);
        float co = cos(time);
        vec2 uv = vec2(c.x * co - c.y * s, c.x * s + c.y * co) + 0.5;
        vec4 decal = texture(texture2, uv);
        FragColor = mix(a, decal, decal.a);
    }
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

void setTransparentBorder(unsigned int texture)
{
    const float border[] = { 0.0f, 0.0f, 0.0f, 0.0f };
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border);
}

const float vertices[] = {
    -0.5f, -0.5f,  0.5f,  0.0f, 0.0f,
     0.5f, -0.5f,  0.5f,  1.0f, 0.0f,
     0.5f,  0.5f,  0.5f,  1.0f, 1.0f,
     0.5f,  0.5f,  0.5f,  1.0f, 1.0f,
    -0.5f,  0.5f,  0.5f,  0.0f, 1.0f,
    -0.5f, -0.5f,  0.5f,  0.0f, 0.0f,

    -0.5f, -0.5f, -0.5f,  1.0f, 0.0f,
     0.5f,  0.5f, -0.5f,  0.0f, 1.0f,
     0.5f, -0.5f, -0.5f,  0.0f, 0.0f,
     0.5f,  0.5f, -0.5f,  0.0f, 1.0f,
    -0.5f, -0.5f, -0.5f,  1.0f, 0.0f,
    -0.5f,  0.5f, -0.5f,  1.0f, 1.0f,

    -0.5f,  0.5f,  0.5f,  1.0f, 1.0f,
    -0.5f,  0.5f, -0.5f,  0.0f, 1.0f,
    -0.5f, -0.5f, -0.5f,  0.0f, 0.0f,
    -0.5f, -0.5f, -0.5f,  0.0f, 0.0f,
    -0.5f, -0.5f,  0.5f,  1.0f, 0.0f,
    -0.5f,  0.5f,  0.5f,  1.0f, 1.0f,

     0.5f,  0.5f,  0.5f,  0.0f, 1.0f,
     0.5f, -0.5f, -0.5f,  1.0f, 0.0f,
     0.5f,  0.5f, -0.5f,  1.0f, 1.0f,
     0.5f, -0.5f, -0.5f,  1.0f, 0.0f,
     0.5f,  0.5f,  0.5f,  0.0f, 1.0f,
     0.5f, -0.5f,  0.5f,  0.0f, 0.0f,

    -0.5f,  0.5f, -0.5f,  0.0f, 1.0f,
     0.5f,  0.5f,  0.5f,  1.0f, 0.0f,
     0.5f,  0.5f, -0.5f,  1.0f, 1.0f,
     0.5f,  0.5f,  0.5f,  1.0f, 0.0f,
    -0.5f,  0.5f, -0.5f,  0.0f, 1.0f,
    -0.5f,  0.5f,  0.5f,  0.0f, 0.0f,

    -0.5f, -0.5f, -0.5f,  0.0f, 0.0f,
     0.5f, -0.5f, -0.5f,  1.0f, 0.0f,
     0.5f, -0.5f,  0.5f,  1.0f, 1.0f,
     0.5f, -0.5f,  0.5f,  1.0f, 1.0f,
    -0.5f, -0.5f,  0.5f,  0.0f, 1.0f,
    -0.5f, -0.5f, -0.5f,  0.0f, 0.0f
};

int main()
{
    if (!glfwInit()) {
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(WIDTH, HEIGHT, "Week 12 - Multiple textures", nullptr, nullptr);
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

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    unsigned int vs = glCreateShader(GL_VERTEX_SHADER);
    unsigned int fs = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(vs, 1, &vertexSource, nullptr);
    glShaderSource(fs, 1, &fragmentSource, nullptr);
    if (!compileShader(vs) || !compileShader(fs)) {
        return -1;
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
        return -1;
    }

    int units = 0;
    glGetIntegerv(GL_MAX_TEXTURE_IMAGE_UNITS, &units);
    std::cout << "GL_MAX_TEXTURE_IMAGE_UNITS = " << units << std::endl;

    std::string p1 = std::string(ASSET_DIR) + "/container.png";
    std::string p2 = std::string(ASSET_DIR) + "/pattern.png";
    std::string p3 = std::string(ASSET_DIR) + "/logo.png";
    unsigned int tex1 = loadTexture(p1.c_str());
    unsigned int tex2 = loadTexture(p2.c_str());
    unsigned int tex3 = loadTexture(p3.c_str());
    setTransparentBorder(tex3);
    std::cout << "tex1 = " << tex1 << "  tex2 = " << tex2 << "  tex3 = " << tex3 << std::endl;

    const int modelLoc = glGetUniformLocation(program, "model");
    const int viewLoc = glGetUniformLocation(program, "view");
    const int projectionLoc = glGetUniformLocation(program, "projection");
    const int texture1Loc = glGetUniformLocation(program, "texture1");
    const int texture2Loc = glGetUniformLocation(program, "texture2");
    const int texture3Loc = glGetUniformLocation(program, "texture3");
    const int blendLoc = glGetUniformLocation(program, "blend");
    const int timeLoc = glGetUniformLocation(program, "time");
    const int modeLoc = glGetUniformLocation(program, "mode");

    glUseProgram(program);
    glUniform1i(texture1Loc, 0);
    glUniform1i(texture2Loc, 1);
    glUniform1i(texture3Loc, 2);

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

        char buf[192];
        snprintf(buf, sizeof(buf), "Week 12 | %s | blend=%.2f%s%s%s%s | fov=%.1f",
                 modeNames[mode], blend,
                 autoBlend ? " [auto]" : "",
                 faceBlend ? " [faces]" : "",
                 brokenUnits ? " [broken units]" : "",
                 wrongId ? " [wrong id]" : "",
                 fov);
        glfwSetWindowTitle(window, buf);

        glClearColor(.075f, .09f, .14f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        const glm::mat4 view = glm::lookAt(camPos, camPos + camFront, camUp);
        const glm::mat4 projection = glm::perspective(
            glm::radians(fov), (float)gWidth / (float)gHeight, 0.1f, 100.0f);

        glUseProgram(program);
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));
        glUniform1f(blendLoc, blend);
        glUniform1f(timeLoc, now);
        glUniform1i(modeLoc, mode);

        if (samplersDirty) {
            glUniform1i(texture2Loc, wrongId ? (int)tex2 : 1);
            samplersDirty = false;
        }

        const bool logoOnSecond = mode == MODE_DECAL || mode == MODE_ROTATE;
        const unsigned int second = logoOnSecond ? tex3 : tex2;

        if (brokenUnits) {
            for (int i = 2; i >= 0; i--) {
                glActiveTexture(GL_TEXTURE0 + i);
                glBindTexture(GL_TEXTURE_2D, 0);
            }
            glBindTexture(GL_TEXTURE_2D, tex1);
            glBindTexture(GL_TEXTURE_2D, second);
        } else {
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, tex1);
            glActiveTexture(GL_TEXTURE1);
            glBindTexture(GL_TEXTURE_2D, second);
            glActiveTexture(GL_TEXTURE2);
            glBindTexture(GL_TEXTURE_2D, mode == MODE_THREE ? tex3 : 0);
        }

        glBindVertexArray(vao);
        for (int i = 0; i < cubeCount; i++) {
            glm::mat4 model(1.0f);
            model = glm::translate(model, cubePositions[i]);
            model = glm::rotate(model, glm::radians(25.0f * i), glm::vec3(1.0f, 0.3f, 0.5f));
            glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
            if (faceBlend) {
                for (int f = 0; f < 6; ++f) {
                    glUniform1f(blendLoc, f / 5.0f);
                    glDrawArrays(GL_TRIANGLES, f * 6, 6);
                }
            } else {
                glDrawArrays(GL_TRIANGLES, 0, 36);
            }
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteTextures(1, &tex1);
    glDeleteTextures(1, &tex2);
    glDeleteTextures(1, &tex3);
    glDeleteProgram(program);
    glDeleteBuffers(1, &vbo);
    glDeleteVertexArrays(1, &vao);
    glfwTerminate();
    return 0;
}

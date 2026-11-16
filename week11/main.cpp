#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <cmath>
#include <cstdio>
#include <iomanip>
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

float uvScale = 1.0f;
const float UV_MIN = 0.5f;
const float UV_MAX = 8.0f;

const float vertexUVOptions[] = { 1.0f, 2.0f, 0.1f };
int vertexUVIndex = 0;

const GLint wrapModes[] = { GL_REPEAT, GL_MIRRORED_REPEAT, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_BORDER };
const char* wrapNames[] = { "GL_REPEAT", "GL_MIRRORED_REPEAT", "GL_CLAMP_TO_EDGE", "GL_CLAMP_TO_BORDER" };
int wrapIndex = 0;

bool magNearest = false;
bool minMipmap = true;
bool blackCubeBug = false;
bool noMipmapTexture = false;
bool useMyTexture = false;
bool tintOn = false;
bool flowOn = false;
bool floorOn = false;
bool anisoOn = false;
float maxAniso = 1.0f;

bool textureDirty = true;
bool verticesDirty = true;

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

void printTextureState()
{
    std::cout << "wrap = " << wrapNames[wrapIndex]
              << "   MAG = " << (blackCubeBug ? "GL_LINEAR_MIPMAP_LINEAR (қате)" : (magNearest ? "GL_NEAREST" : "GL_LINEAR"))
              << "   MIN = " << (minMipmap ? "GL_LINEAR_MIPMAP_LINEAR" : "GL_LINEAR")
              << "   vertex UV x" << vertexUVOptions[vertexUVIndex]
              << "   aniso = " << (anisoOn ? maxAniso : 1.0f) << '\n';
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

    if (glfwGetKey(window, GLFW_KEY_RIGHT_BRACKET) == GLFW_PRESS) uvScale += 2.0f * dt;
    if (glfwGetKey(window, GLFW_KEY_LEFT_BRACKET) == GLFW_PRESS) uvScale -= 2.0f * dt;
    if (uvScale < UV_MIN) uvScale = UV_MIN;
    if (uvScale > UV_MAX) uvScale = UV_MAX;

    for (int i = 0; i < 4; i++) {
        if (keyPressedOnce(window, GLFW_KEY_1 + i)) {
            wrapIndex = i;
            textureDirty = true;
        }
    }
    if (keyPressedOnce(window, GLFW_KEY_N)) { magNearest = !magNearest; textureDirty = true; }
    if (keyPressedOnce(window, GLFW_KEY_M)) { minMipmap = !minMipmap; textureDirty = true; }
    if (keyPressedOnce(window, GLFW_KEY_B)) { blackCubeBug = !blackCubeBug; textureDirty = true; }
    if (keyPressedOnce(window, GLFW_KEY_K)) {
        noMipmapTexture = !noMipmapTexture;
        std::cout << (noMipmapTexture ? "glGenerateMipmap-сыз текстура" : "қалыпты текстура") << '\n';
    }
    if (keyPressedOnce(window, GLFW_KEY_G)) { anisoOn = !anisoOn; textureDirty = true; }
    if (keyPressedOnce(window, GLFW_KEY_V)) {
        vertexUVIndex = (vertexUVIndex + 1) % 3;
        verticesDirty = true;
        textureDirty = true;
    }
    if (keyPressedOnce(window, GLFW_KEY_T)) useMyTexture = !useMyTexture;
    if (keyPressedOnce(window, GLFW_KEY_C)) tintOn = !tintOn;
    if (keyPressedOnce(window, GLFW_KEY_F)) flowOn = !flowOn;
    if (keyPressedOnce(window, GLFW_KEY_L)) floorOn = !floorOn;
    if (keyPressedOnce(window, GLFW_KEY_I)) invertY = !invertY;
    if (keyPressedOnce(window, GLFW_KEY_P)) printTextureState();

    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS) {
        resetCamera();
        uvScale = 1.0f;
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

uniform sampler2D ourTexture;
uniform float uvScale;
uniform float time;
uniform vec3 tint;

void main()
{
    vec2 uv = vTexCoord * uvScale + vec2(0.0, time * 0.1);
    vec4 color = texture(ourTexture, uv);
    if (color.a < 0.1) {
        discard;
    }
    FragColor = color * vec4(tint, 1.0);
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

void applyTextureParams(unsigned int texture)
{
    glBindTexture(GL_TEXTURE_2D, texture);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrapModes[wrapIndex]);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrapModes[wrapIndex]);
    float border[] = { 1.0f, 0.0f, 0.0f, 1.0f };
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, minMipmap ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);

    if (blackCubeBug) {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        GLenum err = glGetError();
        if (err != GL_NO_ERROR) {
            std::cout << "glGetError() = 0x" << std::hex << err << std::dec << '\n';
        }
    } else {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, magNearest ? GL_NEAREST : GL_LINEAR);
    }

    if (GLAD_GL_ARB_texture_filter_anisotropic || GLAD_GL_EXT_texture_filter_anisotropic) {
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY, anisoOn ? maxAniso : 1.0f);
    }
}

const float baseVertices[] = {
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

void uploadVertices(unsigned int vbo)
{
    float vertices[36 * 5];
    const float k = vertexUVOptions[vertexUVIndex];
    for (int i = 0; i < 36; i++) {
        vertices[i * 5 + 0] = baseVertices[i * 5 + 0];
        vertices[i * 5 + 1] = baseVertices[i * 5 + 1];
        vertices[i * 5 + 2] = baseVertices[i * 5 + 2];
        vertices[i * 5 + 3] = baseVertices[i * 5 + 3] * k;
        vertices[i * 5 + 4] = baseVertices[i * 5 + 4] * k;
    }
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
}

int main()
{
    if (!glfwInit()) {
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(WIDTH, HEIGHT, "Week 11 - Textures", nullptr, nullptr);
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
    uploadVertices(vbo);
    verticesDirty = false;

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

    if (GLAD_GL_ARB_texture_filter_anisotropic || GLAD_GL_EXT_texture_filter_anisotropic) {
        glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY, &maxAniso);
        std::cout << "max anisotropy = " << maxAniso << '\n';
    }

    std::string path = std::string(ASSET_DIR) + "/container.png";
    unsigned int texture = loadTexture(path.c_str());
    unsigned int brokenTexture = loadTexture(path.c_str(), false);
    std::string myPath = std::string(ASSET_DIR) + "/my_texture.png";
    unsigned int myTexture = loadTexture(myPath.c_str());

    const int modelLoc = glGetUniformLocation(program, "model");
    const int viewLoc = glGetUniformLocation(program, "view");
    const int projectionLoc = glGetUniformLocation(program, "projection");
    const int textureLoc = glGetUniformLocation(program, "ourTexture");
    const int uvScaleLoc = glGetUniformLocation(program, "uvScale");
    const int timeLoc = glGetUniformLocation(program, "time");
    const int tintLoc = glGetUniformLocation(program, "tint");

    const glm::vec3 cubePositions[] = {
        glm::vec3( 0.0f,  0.0f,   0.0f),
        glm::vec3( 2.2f,  1.2f,  -4.0f),
        glm::vec3(-2.6f, -0.8f,  -3.5f),
        glm::vec3(-1.5f,  2.5f,  -6.0f),
        glm::vec3( 3.0f, -1.5f,  -7.5f),
        glm::vec3( 0.5f,  3.5f,  -2.5f),
        glm::vec3(-4.0f,  1.0f,  -9.0f),
        glm::vec3( 1.2f, -2.5f,  -5.0f),
        glm::vec3(-3.0f,  0.0f, -40.0f),
        glm::vec3( 0.0f,  1.5f, -40.0f),
        glm::vec3( 3.0f,  0.0f, -40.0f),
        glm::vec3(-1.5f, -1.5f, -42.0f),
        glm::vec3( 1.5f, -1.5f, -38.0f),
        glm::vec3( 0.0f, -0.5f, -44.0f),
    };
    const int cubeCount = sizeof(cubePositions) / sizeof(cubePositions[0]);

    float lastFrame = float(glfwGetTime());
    while (!glfwWindowShouldClose(window)) {
        const float now = float(glfwGetTime());
        const float dt = now - lastFrame;
        lastFrame = now;

        processInput(window, dt);

        if (verticesDirty) {
            uploadVertices(vbo);
            verticesDirty = false;
        }
        if (textureDirty) {
            applyTextureParams(texture);
            applyTextureParams(myTexture);
            printTextureState();
            textureDirty = false;
        }

        char buf[192];
        snprintf(buf, sizeof(buf), "Week 11 | %s | MAG=%s MIN=%s | vUV x%.1f | uvScale=%.2f | fov=%.1f",
                 wrapNames[wrapIndex],
                 blackCubeBug ? "MIPMAP(bug)" : (magNearest ? "NEAREST" : "LINEAR"),
                 minMipmap ? "MIPMAP" : "LINEAR",
                 vertexUVOptions[vertexUVIndex], uvScale, fov);
        glfwSetWindowTitle(window, buf);

        glClearColor(.075f, .09f, .14f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        const glm::mat4 view = glm::lookAt(camPos, camPos + camFront, camUp);
        const glm::mat4 projection = glm::perspective(
            glm::radians(fov), (float)gWidth / (float)gHeight, 0.1f, 100.0f);

        glUseProgram(program);
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));
        glUniform1i(textureLoc, 0);
        glUniform1f(uvScaleLoc, uvScale);
        glUniform1f(timeLoc, flowOn ? now : 0.0f);

        glm::vec3 tint(1.0f);
        if (tintOn) {
            tint = glm::vec3(0.6f + 0.4f * sin(now),
                             0.6f + 0.4f * sin(now + 2.1f),
                             0.6f + 0.4f * sin(now + 4.2f));
        }
        glUniform3fv(tintLoc, 1, glm::value_ptr(tint));

        glActiveTexture(GL_TEXTURE0);
        unsigned int current = useMyTexture ? myTexture : texture;
        if (noMipmapTexture) {
            current = brokenTexture;
        }
        glBindTexture(GL_TEXTURE_2D, current);

        glBindVertexArray(vao);
        for (int i = 0; i < cubeCount; i++) {
            glm::mat4 model(1.0f);
            model = glm::translate(model, cubePositions[i]);
            model = glm::rotate(model, glm::radians(25.0f * i), glm::vec3(1.0f, 0.3f, 0.5f));
            glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
            glDrawArrays(GL_TRIANGLES, 0, 36);
        }

        if (floorOn) {
            glm::mat4 model(1.0f);
            model = glm::translate(model, glm::vec3(0.0f, -4.0f, -20.0f));
            model = glm::scale(model, glm::vec3(60.0f, 0.1f, 60.0f));
            glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
            glUniform1f(uvScaleLoc, uvScale * 30.0f);
            glDrawArrays(GL_TRIANGLES, 0, 36);
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteTextures(1, &texture);
    glDeleteTextures(1, &brokenTexture);
    glDeleteTextures(1, &myTexture);
    glDeleteProgram(program);
    glDeleteBuffers(1, &vbo);
    glDeleteVertexArrays(1, &vao);
    glfwTerminate();
    return 0;
}

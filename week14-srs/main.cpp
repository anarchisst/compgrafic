#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <string>

const unsigned int WIDTH = 1000;
const unsigned int HEIGHT = 700;
int gWidth = WIDTH;
int gHeight = HEIGHT;

const glm::vec3 START_CAM_POS(0.0f, 2.2f, 8.0f);
const float START_YAW = -90.0f;
const float START_PITCH = -6.0f;

glm::vec3 camPos = START_CAM_POS;
glm::vec3 camFront(0.0f, 0.0f, -1.0f);
glm::vec3 camUp(0.0f, 1.0f, 0.0f);

float yaw = START_YAW;
float pitch = START_PITCH;
float lastX = WIDTH / 2.0f;
float lastY = HEIGHT / 2.0f;
bool firstMouse = true;

float fov = 55.0f;
const float FOV_MIN = 1.0f;
const float FOV_MAX = 90.0f;

struct MatPreset {
    float shininess;
    glm::vec3 spec;
    const char* name;
};

const MatPreset row1[5] = {
    {   4.0f, glm::vec3(0.1f), "rubber"  },
    {  16.0f, glm::vec3(0.3f), "wood"    },
    {  32.0f, glm::vec3(0.6f), "plastic" },
    { 128.0f, glm::vec3(0.9f), "metal"   },
    { 256.0f, glm::vec3(1.0f), "chrome"  },
};

const glm::vec3 row1Positions[5] = {
    glm::vec3(-4.0f, 1.3f, -1.5f),
    glm::vec3(-2.0f, 1.3f, -1.5f),
    glm::vec3( 0.0f, 1.3f, -1.5f),
    glm::vec3( 2.0f, 1.3f, -1.5f),
    glm::vec3( 4.0f, 1.3f, -1.5f),
};

const glm::vec3 row2Positions[5] = {
    glm::vec3(-4.0f, -1.3f,  -2.0f),
    glm::vec3(-2.0f, -1.3f,  -6.0f),
    glm::vec3( 0.0f, -1.3f, -10.0f),
    glm::vec3( 2.0f, -1.3f, -16.0f),
    glm::vec3( 4.0f, -1.3f, -24.0f),
};

const glm::vec3 sceneCenter(0.0f, 0.0f, -7.0f);

bool useBlinn = true;
bool useSpecMap = true;
bool useAttenuation = true;
bool spotOn = false;
bool lightMoving = true;
float shininessScale = 1.0f;
float lightTime = 0.0f;
glm::vec3 lightPos(0.0f, 1.6f, 1.5f);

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
    camPos = START_CAM_POS;
    yaw = START_YAW;
    pitch = START_PITCH;
    fov = 55.0f;
    updateCamFront();
}

glm::vec3 lightPathPosition(float t)
{
    return glm::vec3(4.5f * sin(0.5f * t), 1.6f, 1.5f);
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
    lastX = (float)xpos;
    lastY = (float)ypos;

    const float sensitivity = 0.1f;
    yaw += xoffset * sensitivity;
    pitch += yoffset * sensitivity;

    if (pitch > 89.0f) pitch = 89.0f;
    if (pitch < -89.0f) pitch = -89.0f;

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

    float camSpeed = 3.0f * dt;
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

    if (keyPressedOnce(window, GLFW_KEY_B)) useBlinn = !useBlinn;
    if (keyPressedOnce(window, GLFW_KEY_M)) useSpecMap = !useSpecMap;
    if (keyPressedOnce(window, GLFW_KEY_N)) useAttenuation = !useAttenuation;
    if (keyPressedOnce(window, GLFW_KEY_P)) spotOn = !spotOn;
    if (keyPressedOnce(window, GLFW_KEY_L)) lightMoving = !lightMoving;

    if (glfwGetKey(window, GLFW_KEY_RIGHT_BRACKET) == GLFW_PRESS)
        shininessScale = std::min(4.0f, shininessScale * (1.0f + 1.5f * dt));
    if (glfwGetKey(window, GLFW_KEY_LEFT_BRACKET) == GLFW_PRESS)
        shininessScale = std::max(0.5f, shininessScale / (1.0f + 1.5f * dt));

    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS) {
        resetCamera();
    }
}

const char* litVertexSource = R"(#version 330 core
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

const char* litFragmentSource = R"(#version 330 core
struct Material {
    vec3  ambient;
    vec3  diffuse;
    vec3  specular;
    float shininess;
};

struct Light {
    vec3  position;
    vec3  direction;
    float cutOff;
    float outerCutOff;

    vec3  ambient;
    vec3  diffuse;
    vec3  specular;

    float Kc, Kl, Kq;
};

in vec3 FragPos;
in vec3 Normal;
in vec2 vTexCoord;
out vec4 FragColor;

uniform Material material;
uniform Light light;
uniform vec3 viewPos;
uniform bool useBlinn;
uniform bool useSpecMap;
uniform bool useAttenuation;
uniform bool spotOn;
uniform sampler2D diffuseMap;
uniform sampler2D specularMap;

void main()
{
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(light.position - FragPos);
    vec3 viewDir = normalize(viewPos - FragPos);

    vec3 ambient = light.ambient * material.ambient;

    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = light.diffuse * (diff * material.diffuse);

    float spec;
    if (useBlinn) {
        vec3 halfway = normalize(lightDir + viewDir);
        spec = pow(max(dot(norm, halfway), 0.0), material.shininess);
    } else {
        vec3 reflectDir = reflect(-lightDir, norm);
        spec = pow(max(dot(reflectDir, viewDir), 0.0), material.shininess);
    }

    vec3 specMask = vec3(1.0);
    if (useSpecMap) {
        specMask = texture(specularMap, vTexCoord).rgb;
    }
    vec3 specular = light.specular * spec * material.specular * specMask;

    if (spotOn) {
        float theta = dot(lightDir, normalize(-light.direction));
        float epsilon = light.cutOff - light.outerCutOff;
        float intensity = clamp((theta - light.outerCutOff) / epsilon, 0.0, 1.0);
        diffuse *= intensity;
        specular *= intensity;
    }

    float att = 1.0;
    if (useAttenuation) {
        float d = length(light.position - FragPos);
        att = 1.0 / (light.Kc + light.Kl * d + light.Kq * d * d);
    }
    ambient *= att;
    diffuse *= att;
    specular *= att;

    vec3 albedo = texture(diffuseMap, vTexCoord).rgb;
    FragColor = vec4((ambient + diffuse) * albedo + specular, 1.0);
}
)";

const char* lampVertexSource = R"(#version 330 core
layout (location = 0) in vec3 aPos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    gl_Position = projection * view * model * vec4(aPos, 1.0);
}
)";

const char* lampFragmentSource = R"(#version 330 core
out vec4 FragColor;

void main()
{
    FragColor = vec4(1.0);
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

unsigned int createProgram(const char* vertexSource, const char* fragmentSource)
{
    unsigned int vs = glCreateShader(GL_VERTEX_SHADER);
    unsigned int fs = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(vs, 1, &vertexSource, nullptr);
    glShaderSource(fs, 1, &fragmentSource, nullptr);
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

unsigned int loadTexture(const char* path)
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
        GLenum fmt = (n == 4) ? GL_RGBA : (n == 1 ? GL_RED : GL_RGB);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, fmt, w, h, 0, fmt, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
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

void drawCube(unsigned int shader, const glm::vec3& position, const MatPreset& mat)
{
    glm::mat4 model = glm::translate(glm::mat4(1.0f), position);
    glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(model)));
    setMat4(shader, "model", model);
    setMat3(shader, "normalMatrix", normalMatrix);

    setVec3(shader, "material.specular", mat.spec);
    setFloat(shader, "material.shininess", mat.shininess * shininessScale);

    glDrawArrays(GL_TRIANGLES, 0, 36);
}

int main()
{
    if (!glfwInit()) {
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(WIDTH, HEIGHT, "Week 14 SRS - Material stand", nullptr, nullptr);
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
    updateCamFront();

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

    unsigned int shader = createProgram(litVertexSource, litFragmentSource);
    unsigned int lampShader = createProgram(lampVertexSource, lampFragmentSource);
    if (!shader || !lampShader) {
        glfwTerminate();
        return -1;
    }

    unsigned int diffuseTex = loadTexture(
        (std::string(ASSET_DIR) + "/container.png").c_str());
    unsigned int specularTex = loadTexture(
        (std::string(ASSET_DIR) + "/container_specular.png").c_str());

    glUseProgram(shader);
    glUniform1i(glGetUniformLocation(shader, "diffuseMap"), 0);
    glUniform1i(glGetUniformLocation(shader, "specularMap"), 1);

    glUniform3f(glGetUniformLocation(shader, "material.ambient"), 1.0f, 1.0f, 1.0f);
    glUniform3f(glGetUniformLocation(shader, "material.diffuse"), 1.0f, 1.0f, 1.0f);

    glUniform3f(glGetUniformLocation(shader, "light.ambient"), 0.2f, 0.2f, 0.2f);
    glUniform3f(glGetUniformLocation(shader, "light.diffuse"), 0.8f, 0.8f, 0.8f);
    glUniform3f(glGetUniformLocation(shader, "light.specular"), 1.0f, 1.0f, 1.0f);
    glUniform1f(glGetUniformLocation(shader, "light.Kc"), 1.0f);
    glUniform1f(glGetUniformLocation(shader, "light.Kl"), 0.09f);
    glUniform1f(glGetUniformLocation(shader, "light.Kq"), 0.032f);
    glUniform1f(glGetUniformLocation(shader, "light.cutOff"), glm::cos(glm::radians(12.5f)));
    glUniform1f(glGetUniformLocation(shader, "light.outerCutOff"), glm::cos(glm::radians(17.5f)));

    float lastFrame = float(glfwGetTime());
    while (!glfwWindowShouldClose(window)) {
        const float now = float(glfwGetTime());
        const float dt = now - lastFrame;
        lastFrame = now;

        processInput(window, dt);

        if (lightMoving) {
            lightTime += dt;
        }
        lightPos = lightPathPosition(lightTime);
        const glm::vec3 spotDirection = glm::normalize(sceneCenter - lightPos);

        char title[256];
        snprintf(title, sizeof(title),
                 "Week 14 SRS | B: %s | M: map %s | N: attenuation %s | P: %s | shininess x%.2f",
                 useBlinn ? "Blinn-Phong" : "Phong",
                 useSpecMap ? "ON" : "OFF",
                 useAttenuation ? "ON" : "OFF",
                 spotOn ? "spotlight" : "point",
                 shininessScale);
        glfwSetWindowTitle(window, title);

        glClearColor(0.02f, 0.02f, 0.03f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        const glm::mat4 view = glm::lookAt(camPos, camPos + camFront, camUp);
        const glm::mat4 projection = glm::perspective(
            glm::radians(fov), (float)gWidth / (float)gHeight, 0.1f, 100.0f);

        glUseProgram(shader);
        setMat4(shader, "view", view);
        setMat4(shader, "projection", projection);
        glUniform3fv(glGetUniformLocation(shader, "viewPos"), 1, glm::value_ptr(camPos));

        setVec3(shader, "light.position", lightPos);
        setVec3(shader, "light.direction", spotDirection);

        setInt(shader, "useBlinn", useBlinn);
        setInt(shader, "useSpecMap", useSpecMap);
        setInt(shader, "useAttenuation", useAttenuation);
        setInt(shader, "spotOn", spotOn);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, diffuseTex);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, specularTex);

        glBindVertexArray(vao);
        for (int i = 0; i < 5; i++) {
            drawCube(shader, row1Positions[i], row1[i]);
        }
        for (int i = 0; i < 5; i++) {
            drawCube(shader, row2Positions[i], row1[2]);
        }

        glUseProgram(lampShader);
        setMat4(lampShader, "view", view);
        setMat4(lampShader, "projection", projection);
        glm::mat4 lampModel = glm::translate(glm::mat4(1.0f), lightPos);
        lampModel = glm::scale(lampModel, glm::vec3(0.15f));
        setMat4(lampShader, "model", lampModel);
        glDrawArrays(GL_TRIANGLES, 0, 36);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteTextures(1, &diffuseTex);
    glDeleteTextures(1, &specularTex);
    glDeleteProgram(shader);
    glDeleteProgram(lampShader);
    glDeleteBuffers(1, &vbo);
    glDeleteVertexArrays(1, &vao);
    glfwTerminate();
    return 0;
}

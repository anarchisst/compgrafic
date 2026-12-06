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

glm::vec3 camPos(0.0f, 0.5f, 3.5f);
glm::vec3 camFront(0.0f, 0.0f, -1.0f);
glm::vec3 camUp(0.0f, 1.0f, 0.0f);

float yaw = -90.0f;
float pitch = -8.0f;
float lastX = WIDTH / 2.0f;
float lastY = HEIGHT / 2.0f;
bool firstMouse = true;

float fov = 45.0f;
const float FOV_MIN = 1.0f;
const float FOV_MAX = 90.0f;

bool invertY = false;

struct AttenuationSet {
    const char* name;
    float Kc, Kl, Kq;
};

const AttenuationSet attSets[] = {
    { "50",  1.0f, 0.09f,  0.032f  },
    { "7",   1.0f, 0.7f,   1.8f    },
    { "20",  1.0f, 0.22f,  0.20f   },
    { "100", 1.0f, 0.045f, 0.0075f },
};
int attIndex = 0;

struct MaterialPreset {
    const char* name;
    glm::vec3 specular;
    float shininess;
};

const MaterialPreset materialPresets[] = {
    { "container", glm::vec3(1.0f), 32.0f  },
    { "rubber",    glm::vec3(0.1f), 4.0f   },
    { "plastic",   glm::vec3(0.6f), 32.0f  },
    { "chrome",    glm::vec3(1.0f), 128.0f },
};
int materialIndex = 0;
glm::vec3 materialSpecular = materialPresets[0].specular;
float shininess = materialPresets[0].shininess;

const char* specModeNames[] = { "map", "no map", "inverted map" };
int specMode = 0;

bool useBlinn = true;
bool bWas = false;
bool lightMoving = true;
bool rowScene = false;
bool colorOn = false;
bool twoLights = false;
bool spotOn = false;
bool floorOn = false;

glm::vec3 lightPos(1.2f, 1.0f, 2.0f);
glm::vec3 lightPos2(-1.8f, 0.4f, 1.2f);
const glm::vec3 rowLightPos(0.0f, 0.9f, -1.0f);
float lightTime = 0.0f;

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
    camPos = glm::vec3(0.0f, 0.5f, 3.5f);
    yaw = -90.0f;
    pitch = -8.0f;
    fov = 45.0f;
    updateCamFront();
}

void setMaterial(int index)
{
    materialIndex = index;
    materialSpecular = materialPresets[index].specular;
    shininess = materialPresets[index].shininess;
}

void printState()
{
    std::cout << "model = " << (useBlinn ? "Blinn-Phong" : "Phong")
              << "   shininess = " << shininess
              << "   material = " << materialPresets[materialIndex].name
              << "   att = " << attSets[attIndex].name
              << "   specMap = " << specModeNames[specMode]
              << "   lightPos = (" << lightPos.x << ", " << lightPos.y << ", " << lightPos.z << ")"
              << "   camPos = (" << camPos.x << ", " << camPos.y << ", " << camPos.z << ")"
              << "   yaw = " << yaw << "   pitch = " << pitch << std::endl;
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

    bool bNow = glfwGetKey(window, GLFW_KEY_B) == GLFW_PRESS;
    if (bNow && !bWas) useBlinn = !useBlinn;
    bWas = bNow;

    if (glfwGetKey(window, GLFW_KEY_RIGHT_BRACKET) == GLFW_PRESS)
        shininess = std::min(256.0f, shininess * (1.0f + 1.5f * dt));
    if (glfwGetKey(window, GLFW_KEY_LEFT_BRACKET) == GLFW_PRESS)
        shininess = std::max(2.0f, shininess / (1.0f + 1.5f * dt));

    if (keyPressedOnce(window, GLFW_KEY_1)) attIndex = (attIndex == 1) ? 0 : 1;
    if (keyPressedOnce(window, GLFW_KEY_2)) attIndex = (attIndex == 2) ? 0 : 2;
    if (keyPressedOnce(window, GLFW_KEY_3)) attIndex = (attIndex == 3) ? 0 : 3;

    if (keyPressedOnce(window, GLFW_KEY_F1)) setMaterial(materialIndex == 1 ? 0 : 1);
    if (keyPressedOnce(window, GLFW_KEY_F2)) setMaterial(materialIndex == 2 ? 0 : 2);
    if (keyPressedOnce(window, GLFW_KEY_F3)) setMaterial(materialIndex == 3 ? 0 : 3);

    if (keyPressedOnce(window, GLFW_KEY_N)) specMode = (specMode + 1) % 3;
    if (keyPressedOnce(window, GLFW_KEY_M)) lightMoving = !lightMoving;
    if (keyPressedOnce(window, GLFW_KEY_G)) rowScene = !rowScene;
    if (keyPressedOnce(window, GLFW_KEY_C)) colorOn = !colorOn;
    if (keyPressedOnce(window, GLFW_KEY_V)) twoLights = !twoLights;
    if (keyPressedOnce(window, GLFW_KEY_T)) spotOn = !spotOn;
    if (keyPressedOnce(window, GLFW_KEY_F)) floorOn = !floorOn;
    if (keyPressedOnce(window, GLFW_KEY_I)) invertY = !invertY;
    if (keyPressedOnce(window, GLFW_KEY_P)) printState();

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
uniform float uvScale;

void main()
{
    FragPos = vec3(model * vec4(aPos, 1.0));
    Normal = normalMatrix * aNormal;
    vTexCoord = aTexCoord * uvScale;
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
uniform Light light2;
uniform vec3 viewPos;
uniform bool useBlinn;
uniform int specMode;
uniform bool twoLights;
uniform bool spotOn;
uniform vec3 spotDirection;
uniform float cutOff;
uniform float outerCutOff;
uniform sampler2D diffuseMap;
uniform sampler2D specularMap;

vec3 specMask()
{
    vec3 m = texture(specularMap, vTexCoord).rgb;
    if (specMode == 1) return vec3(1.0);
    if (specMode == 2) return vec3(1.0) - m;
    return m;
}

void calcLight(Light L, vec3 norm, vec3 viewDir, bool spot, inout vec3 lit, inout vec3 shine)
{
    vec3 lightDir = normalize(L.position - FragPos);

    vec3 ambient = L.ambient * material.ambient;

    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = L.diffuse * (diff * material.diffuse);

    float spec;
    if (useBlinn) {
        vec3 halfway = normalize(lightDir + viewDir);
        spec = pow(max(dot(norm, halfway), 0.0), material.shininess);
    } else {
        vec3 reflectDir = reflect(-lightDir, norm);
        spec = pow(max(dot(reflectDir, viewDir), 0.0), material.shininess);
    }
    vec3 specular = L.specular * spec * material.specular * specMask();

    if (spot) {
        float theta = dot(lightDir, normalize(-spotDirection));
        float intensity = smoothstep(outerCutOff, cutOff, theta);
        diffuse *= intensity;
        specular *= intensity;
    }

    float d = length(L.position - FragPos);
    float att = 1.0 / (L.Kc + L.Kl * d + L.Kq * d * d);

    ambient *= att;
    diffuse *= att;
    specular *= att;

    lit += ambient + diffuse;
    shine += specular;
}

void main()
{
    vec3 norm = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);

    vec3 lit = vec3(0.0);
    vec3 shine = vec3(0.0);
    calcLight(light, norm, viewDir, spotOn, lit, shine);
    if (twoLights) {
        calcLight(light2, norm, viewDir, false, lit, shine);
    }

    vec3 albedo = texture(diffuseMap, vTexCoord).rgb;
    FragColor = vec4(lit * albedo + shine, 1.0);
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

void setLight(unsigned int program, const std::string& name, const glm::vec3& position,
              const glm::vec3& color, const AttenuationSet& att)
{
    setVec3(program, (name + ".position").c_str(), position);
    setVec3(program, (name + ".ambient").c_str(), 0.2f * color);
    setVec3(program, (name + ".diffuse").c_str(), 0.8f * color);
    setVec3(program, (name + ".specular").c_str(), 1.0f * color);
    setFloat(program, (name + ".Kc").c_str(), att.Kc);
    setFloat(program, (name + ".Kl").c_str(), att.Kl);
    setFloat(program, (name + ".Kq").c_str(), att.Kq);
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
        GLenum fmt = (n == 4) ? GL_RGBA : (n == 1 ? GL_RED : GL_RGB);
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

    GLFWwindow* window = glfwCreateWindow(WIDTH, HEIGHT, "Week 14 - Blinn-Phong", nullptr, nullptr);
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
    setFloat(shader, "cutOff", glm::cos(glm::radians(12.5f)));
    setFloat(shader, "outerCutOff", glm::cos(glm::radians(17.5f)));

    const glm::vec3 cubePositions[] = {
        glm::vec3( 0.0f,  0.0f,   0.0f),
        glm::vec3( 2.2f,  1.2f,  -4.0f),
        glm::vec3(-2.6f, -0.8f,  -3.5f),
        glm::vec3(-1.5f,  2.5f,  -6.0f),
        glm::vec3( 3.0f, -1.5f,  -7.5f),
    };
    const int cubeCount = sizeof(cubePositions) / sizeof(cubePositions[0]);

    const float rowZ[] = { 0.0f, -2.0f, -5.0f, -9.0f, -14.0f, -20.0f, -26.0f, -33.0f, -40.0f };
    const int ROW_COUNT = sizeof(rowZ) / sizeof(rowZ[0]);
    glm::vec3 rowPositions[ROW_COUNT];
    for (int i = 0; i < ROW_COUNT; i++) {
        rowPositions[i] = glm::vec3((i % 2 == 0) ? -0.8f : 0.8f, 0.0f, rowZ[i]);
    }

    float lastFrame = float(glfwGetTime());
    while (!glfwWindowShouldClose(window)) {
        const float now = float(glfwGetTime());
        const float dt = now - lastFrame;
        lastFrame = now;

        processInput(window, dt);

        if (lightMoving) {
            lightTime += dt;
        }
        if (rowScene) {
            lightPos = rowLightPos;
        } else {
            lightPos = glm::vec3(
                2.0f * sin(lightTime * 0.7f),
                1.0f + 0.5f * sin(lightTime * 0.4f),
                2.0f * cos(lightTime * 0.7f)
            );
        }

        glm::vec3 lightColor(1.0f);
        glm::vec3 lightColor2(0.0f);
        if (colorOn) {
            lightColor = glm::vec3(sin(now * 2.0f) * 0.5f + 0.5f,
                                   sin(now * 0.7f) * 0.5f + 0.5f,
                                   sin(now * 1.3f) * 0.5f + 0.5f);
        }
        if (twoLights) {
            lightColor = glm::vec3(1.0f, 0.15f, 0.15f);
            lightColor2 = glm::vec3(0.15f, 0.3f, 1.0f);
        }

        glm::vec3 shadingLightPos = spotOn ? camPos : lightPos;

        char buf[256];
        snprintf(buf, sizeof(buf), "Week 14 | %s | shininess=%.1f | %s | att=%s | spec %s%s%s%s%s%s",
                 useBlinn ? "Blinn-Phong" : "Phong", shininess,
                 materialPresets[materialIndex].name,
                 attSets[attIndex].name,
                 specModeNames[specMode],
                 lightMoving ? "" : " [paused]",
                 colorOn ? " [color]" : "",
                 twoLights ? " [two lights]" : "",
                 spotOn ? " [spotlight]" : "",
                 floorOn ? " [floor]" : "");
        glfwSetWindowTitle(window, buf);

        glClearColor(.02f, .02f, .03f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        const glm::mat4 view = glm::lookAt(camPos, camPos + camFront, camUp);
        const glm::mat4 projection = glm::perspective(
            glm::radians(fov), (float)gWidth / (float)gHeight, 0.1f, 100.0f);

        glUseProgram(shader);
        setMat4(shader, "view", view);
        setMat4(shader, "projection", projection);
        glUniform3fv(glGetUniformLocation(shader, "viewPos"), 1, glm::value_ptr(camPos));

        setVec3(shader, "material.specular", materialSpecular);
        glUniform1f(glGetUniformLocation(shader, "material.shininess"), shininess);

        setLight(shader, "light", shadingLightPos, lightColor, attSets[attIndex]);
        setLight(shader, "light2", lightPos2, lightColor2, attSets[attIndex]);

        setInt(shader, "useBlinn", useBlinn);
        setInt(shader, "specMode", specMode);
        setInt(shader, "twoLights", twoLights);
        setInt(shader, "spotOn", spotOn);
        setVec3(shader, "spotDirection", camFront);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, diffuseTex);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, specularTex);

        glBindVertexArray(vao);
        setFloat(shader, "uvScale", 1.0f);
        const int count = rowScene ? ROW_COUNT : cubeCount;
        for (int i = 0; i < count; i++) {
            glm::mat4 model(1.0f);
            if (rowScene) {
                model = glm::translate(model, rowPositions[i]);
                model = glm::rotate(model, glm::radians(20.0f), glm::vec3(0.0f, 1.0f, 0.0f));
            } else {
                model = glm::translate(model, cubePositions[i]);
                model = glm::rotate(model, glm::radians(25.0f * i), glm::vec3(1.0f, 0.3f, 0.5f));
            }

            glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(model)));
            setMat4(shader, "model", model);
            setMat3(shader, "normalMatrix", normalMatrix);
            glDrawArrays(GL_TRIANGLES, 0, 36);
        }

        if (floorOn && !rowScene) {
            glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -2.6f, -3.0f));
            model = glm::scale(model, glm::vec3(20.0f, 0.1f, 20.0f));
            glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(model)));
            setMat4(shader, "model", model);
            setMat3(shader, "normalMatrix", normalMatrix);
            setFloat(shader, "uvScale", 10.0f);
            glDrawArrays(GL_TRIANGLES, 0, 36);
        }

        glUseProgram(lampShader);
        setMat4(lampShader, "view", view);
        setMat4(lampShader, "projection", projection);
        if (!spotOn) {
            glm::mat4 lampModel = glm::translate(glm::mat4(1.0f), lightPos);
            lampModel = glm::scale(lampModel, glm::vec3(0.12f));
            setMat4(lampShader, "model", lampModel);
            setVec3(lampShader, "lampColor", lightColor);
            glDrawArrays(GL_TRIANGLES, 0, 36);
        }
        if (twoLights) {
            glm::mat4 lampModel = glm::translate(glm::mat4(1.0f), lightPos2);
            lampModel = glm::scale(lampModel, glm::vec3(0.12f));
            setMat4(lampShader, "model", lampModel);
            setVec3(lampShader, "lampColor", lightColor2);
            glDrawArrays(GL_TRIANGLES, 0, 36);
        }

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

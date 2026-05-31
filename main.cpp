#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <vector>
#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include <stb/stb_image.h>

glm::vec3 cameraPos = glm::vec3(0.0f, 2.0f, 5.0f);
glm::vec3 cameraFront = glm::vec3(0.0f, 0.0f, -1.0f);
glm::vec3 cameraUp = glm::vec3(0.0f, 1.0f, 0.0f);

float deltaTime = 0.0f;
float lastFrame = 0.0f;

bool firstMouse = true;
float yaw = -90.0f, pitch = 0.0f, lastX = 400.0f, lastY = 300.0f;
float platformRotation = 0.0f;

const char* vertexShaderSource = "#version 330 core\n"
"layout (location = 0) in vec3 aPos;\n"
"layout (location = 1) in vec3 aNormal;\n"
"layout (location = 2) in vec2 aTexCoord;\n"
"out vec3 FragPos;\n"
"out vec3 Normal;\n"
"out vec2 TexCoord;\n"
"uniform mat4 model;\n"
"uniform mat4 view;\n"
"uniform mat4 projection;\n"
"uniform vec2 uvScale;\n"
"void main()\n"
"{\n"
"   FragPos = vec3(model * vec4(aPos, 1.0));\n"
"   Normal = mat3(transpose(inverse(model))) * aNormal;\n"
"   TexCoord = aTexCoord * uvScale;\n"
"   gl_Position = projection * view * vec4(FragPos, 1.0);\n"
"}\0";

const char* fragmentShaderSource = "#version 330 core\n"
"out vec4 FragColor;\n"
"in vec3 FragPos;\n"
"in vec3 Normal;\n"
"in vec2 TexCoord;\n"
"uniform sampler2D texture1;\n"
"uniform vec3 lightPos;\n"
"uniform vec3 viewPos;\n"
"uniform vec3 lightColor;\n"
"uniform bool useLighting;\n"
"uniform bool useTextureColor;\n"
"uniform vec3 objectColor;\n"
"void main()\n"
"{\n"
"   vec4 texColor = useTextureColor ? texture(texture1, TexCoord) : vec4(objectColor, 1.0);\n"
"   if(texColor.a < 0.1) discard;\n"
"   \n"
"   if(useLighting) {\n"
"       vec3 norm = normalize(Normal);\n"
"       vec3 lightDir = normalize(lightPos - FragPos);\n"
"       float diff = max(dot(norm, lightDir), 0.0);\n"
"       float spec = pow(max(dot(normalize(viewPos - FragPos), reflect(-lightDir, norm)), 0.0), 64);\n"
"       vec3 resultLight = (0.3 * lightColor) + (diff * lightColor) + (0.7 * spec * lightColor);\n"
"       FragColor = vec4(resultLight * vec3(texColor), 1.0);\n"
"   } else {\n"
"       FragColor = texColor;\n"
"   }\n"
"}\n\0";

void mouse_callback(GLFWwindow* window, double xposIn, double yposIn) {
    float x = static_cast<float>(xposIn), y = static_cast<float>(yposIn);
    if (firstMouse) { lastX = x; lastY = y; firstMouse = false; }
    yaw += (x - lastX) * 0.1f;
    pitch += (lastY - y) * 0.1f;
    lastX = x;
    lastY = y;

    pitch = glm::clamp(pitch, -89.0f, 89.0f);
    cameraFront = glm::normalize(glm::vec3(cos(glm::radians(yaw)) * cos(glm::radians(pitch)),
        sin(glm::radians(pitch)),
        sin(glm::radians(yaw)) * cos(glm::radians(pitch))));
}

void processInput(GLFWwindow* window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    float speed = 2.5f * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        cameraPos += speed * cameraFront;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        cameraPos -= speed * cameraFront;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        cameraPos -= glm::normalize(glm::cross(cameraFront, cameraUp)) * speed;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        cameraPos += glm::normalize(glm::cross(cameraFront, cameraUp)) * speed;

    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
        platformRotation += 60.0f * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
        platformRotation -= 60.0f * deltaTime;
}

unsigned int LoadTexture(const char* path, GLint wrap, GLint filter) {
    unsigned int texID;
    glGenTextures(1, &texID);
    int w, h, ch;
    unsigned char* data = stbi_load(path, &w, &h, &ch, STBI_rgb_alpha);

    glBindTexture(GL_TEXTURE_2D, texID);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    if (data) {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
        if (wrap == GL_CLAMP_TO_BORDER) {
            float bc[] = { 1.0f, 1.0f, 1.0f, 1.0f };
            glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, bc);
        }

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter == GL_LINEAR ? GL_LINEAR_MIPMAP_LINEAR : filter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
    }

    stbi_image_free(data);
    return texID;
}

int main() {
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(800, 600, "showroom", NULL, NULL);
    glfwMakeContextCurrent(window);

    glfwSetFramebufferSizeCallback(window, [](GLFWwindow*, int w, int h) { glViewport(0, 0, w, h); });
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    gladLoadGLLoader((GLADloadproc)glfwGetProcAddress);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    stbi_set_flip_vertically_on_load(true);

    unsigned int vShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vShader);

    unsigned int fShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fShader);

    unsigned int shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vShader);
    glAttachShader(shaderProgram, fShader);
    glLinkProgram(shaderProgram);

    glDeleteShader(vShader);
    glDeleteShader(fShader);

    float vertices[] = {
        -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.0f, 0.0f,
         0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  4.0f, 0.0f,
         0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  4.0f, 0.08f,
        -0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.0f, 0.08f,

        -0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.0f, 0.0f,
         0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  4.0f, 0.0f,
         0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  4.0f, 0.08f,
        -0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.0f, 0.08f,

        -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  4.0f, 0.08f,
        -0.5f,  0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  0.0f, 0.08f,
        -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  0.0f, 0.0f,
        -0.5f, -0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  4.0f, 0.0f,

         0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  0.0f, 0.08f,
         0.5f,  0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  4.0f, 0.08f,
         0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  4.0f, 0.0f,
         0.5f, -0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  0.0f, 0.0f,

        -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  0.0f, 4.0f,
         0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  4.0f, 4.0f,
         0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  4.0f, 0.0f,
        -0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  0.0f, 0.0f,

        -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  0.0f, 4.0f,
         0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  4.0f, 4.0f,
         0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  4.0f, 0.0f,
        -0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  0.0f, 0.0f
    };

    unsigned int indices[] = {
        0, 1, 2, 2, 3, 0,
        4, 5, 6, 6, 7, 4,
        8, 9, 10, 10, 11, 8,
        12, 13, 14, 14, 15, 12,
        16, 17, 18, 18, 19, 16,
        20, 21, 22, 22, 23, 20
    };

    unsigned int VBO, VAO, EBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    unsigned int torchVBO, torchVAO;
    glGenVertexArrays(1, &torchVAO);
    glGenBuffers(1, &torchVBO);

    float torchVertices[] = {
        -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.44f, 0.0f,
         0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.56f, 0.0f,
         0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.56f, 0.62f,
        -0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.44f, 0.62f,

        -0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.44f, 0.0f,
         0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.56f, 0.0f,
         0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.56f, 0.62f,
        -0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.44f, 0.62f,

        -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  0.56f, 0.62f,
        -0.5f,  0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  0.44f, 0.62f,
        -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  0.44f, 0.0f,
        -0.5f, -0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  0.56f, 0.0f,

         0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  0.44f, 0.62f,
         0.5f,  0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  0.56f, 0.62f,
         0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  0.56f, 0.0f,
         0.5f, -0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  0.44f, 0.0f,

        -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  0.44f, 0.0f,
         0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  0.56f, 0.0f,
         0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  0.56f, 0.10f,
        -0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  0.44f, 0.10f,

        -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  0.44f, 0.50f,
         0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  0.56f, 0.50f,
         0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  0.56f, 0.60f,
        -0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  0.44f, 0.60f
    };

    glBindVertexArray(torchVAO);
    glBindBuffer(GL_ARRAY_BUFFER, torchVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(torchVertices), torchVertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    std::vector<float> cylVerts;
    for (int i = 0; i < 32; i++) {
        float a1 = i / 32.0f * 6.2831853f;
        float a2 = (i + 1) / 32.0f * 6.2831853f;

        float x1 = cos(a1), z1 = sin(a1);
        float x2 = cos(a2), z2 = sin(a2);

        cylVerts.insert(cylVerts.end(), {
            0.0f,      0.5f, 0.0f,       0.0f, 1.0f, 0.0f,  0.5f,              0.5f,
            x1 * 0.5f, 0.5f, z1 * 0.5f,  0.0f, 1.0f, 0.0f,  0.5f + 0.5f * x1,  0.5f - 0.5f * z1,
            x2 * 0.5f, 0.5f, z2 * 0.5f,  0.0f, 1.0f, 0.0f,  0.5f + 0.5f * x2,  0.5f - 0.5f * z2
            });

        cylVerts.insert(cylVerts.end(), {
            x1 * 0.5f,  0.5f, z1 * 0.5f,  x1, 0.0f, z1,  -1.0f, -1.0f,
            x1 * 0.5f, -0.5f, z1 * 0.5f,  x1, 0.0f, z1,  -1.0f, -1.0f,
            x2 * 0.5f,  0.5f, z2 * 0.5f,  x2, 0.0f, z2,  -1.0f, -1.0f
            });

        cylVerts.insert(cylVerts.end(), {
            x2 * 0.5f,  0.5f, z2 * 0.5f,  x2, 0.0f, z2,  -1.0f, -1.0f,
            x1 * 0.5f, -0.5f, z1 * 0.5f,  x1, 0.0f, z1,  -1.0f, -1.0f,
            x2 * 0.5f, -0.5f, z2 * 0.5f,  x2, 0.0f, z2,  -1.0f, -1.0f
            });
    }

    unsigned int pedestalVAO, pedestalVBO;
    glGenVertexArrays(1, &pedestalVAO);
    glGenBuffers(1, &pedestalVBO);

    glBindVertexArray(pedestalVAO);
    glBindBuffer(GL_ARRAY_BUFFER, pedestalVBO);
    glBufferData(GL_ARRAY_BUFFER, cylVerts.size() * sizeof(float), cylVerts.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    unsigned int floorTexture = LoadTexture("floor.jpg", GL_REPEAT, GL_LINEAR);
    unsigned int torchTexture = LoadTexture("torch.png", GL_CLAMP_TO_EDGE, GL_NEAREST);
    unsigned int metalTexture = LoadTexture("metal.png", GL_CLAMP_TO_BORDER, GL_LINEAR);

    glUseProgram(shaderProgram);
    glUniform2f(glGetUniformLocation(shaderProgram, "uvScale"), 1.0f, 1.0f);

    while (!glfwWindowShouldClose(window)) {
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        processInput(window);

        glClearColor(0.05f, 0.05f, 0.07f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUniform3f(glGetUniformLocation(shaderProgram, "lightColor"), 2.0f, 2.0f, 2.0f);
        glUniform3f(glGetUniformLocation(shaderProgram, "lightPos"), -4.5f, 0.9f, -4.5f);
        glUniform3f(glGetUniformLocation(shaderProgram, "viewPos"), cameraPos.x, cameraPos.y, cameraPos.z);

        glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
        glm::mat4 projection = glm::perspective(glm::radians(45.0f), 800.0f / 600.0f, 0.1f, 100.0f);

        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

        glBindVertexArray(VAO);
        glUniform1i(glGetUniformLocation(shaderProgram, "useLighting"), 1);
        glUniform1i(glGetUniformLocation(shaderProgram, "useTextureColor"), 1);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, floorTexture);

        glm::mat4 modelFloor = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -0.1f, 0.0f));
        modelFloor = glm::scale(modelFloor, glm::vec3(10.0f, 0.2f, 10.0f));
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(modelFloor));
        glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);

        glBindVertexArray(torchVAO);
        glUniform1i(glGetUniformLocation(shaderProgram, "useLighting"), 0);
        glBindTexture(GL_TEXTURE_2D, torchTexture);

        glm::mat4 modelTorch = glm::translate(glm::mat4(1.0f), glm::vec3(-4.5f, 0.4f, -4.5f));
        modelTorch = glm::scale(modelTorch, glm::vec3(0.16f, 0.8f, 0.16f));
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(modelTorch));
        glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);

        glBindVertexArray(pedestalVAO);
        glUniform1i(glGetUniformLocation(shaderProgram, "useLighting"), 1);
        glBindTexture(GL_TEXTURE_2D, metalTexture);

        glm::mat4 modelPedestal = glm::rotate(glm::mat4(1.0f), glm::radians(platformRotation), glm::vec3(0.0f, 1.0f, 0.0f));
        modelPedestal = glm::scale(modelPedestal, glm::vec3(4.0f, 0.12f, 4.0f));
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(modelPedestal));
        glDrawArrays(GL_TRIANGLES, 0, 32 * 9);

        glBindVertexArray(VAO);
        glUniform1i(glGetUniformLocation(shaderProgram, "useTextureColor"), 0);
        glBindTexture(GL_TEXTURE_2D, 0);

        glm::mat4 carGlobalBase = glm::rotate(glm::mat4(1.0f), glm::radians(platformRotation), glm::vec3(0.0f, 1.0f, 0.0f));
        carGlobalBase = glm::translate(carGlobalBase, glm::vec3(0.0f, 0.06f, 0.0f));

        glUniform3f(glGetUniformLocation(shaderProgram, "objectColor"), 0.8f, 0.1f, 0.1f);
        glm::mat4 modelChassis = glm::translate(carGlobalBase, glm::vec3(0.0f, 0.3f, 0.0f));
        modelChassis = glm::scale(modelChassis, glm::vec3(2.5f, 0.4f, 1.2f));
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(modelChassis));
        glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);

        glUniform3f(glGetUniformLocation(shaderProgram, "objectColor"), 0.15f, 0.15f, 0.15f);
        glm::mat4 modelCabin = glm::translate(carGlobalBase, glm::vec3(-0.2f, 0.7f, 0.0f));
        modelCabin = glm::scale(modelCabin, glm::vec3(1.2f, 0.5f, 1.1f));
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(modelCabin));
        glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);

        glUniform3f(glGetUniformLocation(shaderProgram, "objectColor"), 0.05f, 0.05f, 0.05f);
        glm::vec3 wheels[] = {
            {0.7f, 0.15f, 0.6f},
            {0.7f, 0.15f, -0.6f},
            {-0.7f, 0.15f, 0.6f},
            {-0.7f, 0.15f, -0.6f}
        };
        for (int i = 0; i < 4; i++) {
            glm::mat4 modelWheel = glm::translate(carGlobalBase, wheels[i]);
            modelWheel = glm::scale(modelWheel, glm::vec3(0.45f, 0.45f, 0.25f));
            glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(modelWheel));
            glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
    glDeleteVertexArrays(1, &torchVAO);
    glDeleteBuffers(1, &torchVBO);
    glDeleteVertexArrays(1, &pedestalVAO);
    glDeleteBuffers(1, &pedestalVBO);
    glDeleteProgram(shaderProgram);
    glDeleteTextures(1, &floorTexture);
    glDeleteTextures(1, &torchTexture);
    glDeleteTextures(1, &metalTexture);

    glfwTerminate();
    return 0;
}
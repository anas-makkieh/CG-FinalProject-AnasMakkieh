#pragma warning(disable : 26451)
#define GLEW_STATIC
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <string>
#include <vector>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h" 

// --- الإعدادات الثابتة ---
const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

glm::vec3 playerPos = glm::vec3(1.5f, 0.0f, 1.5f);
float playerYaw = -90.0f;
float cameraPitch = -30.0f;
bool firstMouse = true;
float lastX = 400, lastY = 300;
float deltaTime = 0.0f, lastFrame = 0.0f;
int tokensCollected = 0;
const int tokensToWin = 4;

// مصفوفة المتاهة (1 حائط، 0 أرض، 2 توكن)
int maze[10][12] = {
    {1,1,1,1,1,1,1,1,1,1,1,1}, {1,0,0,0,1,0,0,0,0,2,0,1}, {1,0,1,0,1,0,1,1,1,1,0,1},
    {1,0,1,2,0,0,1,0,2,0,0,1}, {1,0,1,1,1,1,1,0,1,1,1,1}, {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,1,1,1,0,1,1,1,1,1,0,1}, {1,2,0,1,0,1,2,0,0,0,0,1}, {1,0,0,0,0,0,0,1,1,1,2,1},
    {1,1,1,1,1,1,1,1,1,1,1,1}
};

// --- Shaders ---
const char* vertexShaderSource = "#version 330 core\n"
"layout (location = 0) in vec3 aPos; layout (location = 1) in vec2 aTexCoord;\n"
"out vec2 TexCoord; uniform mat4 model; uniform mat4 view; uniform mat4 projection;\n"
"void main() { gl_Position = projection * view * model * vec4(aPos, 1.0); TexCoord = aTexCoord; }";

const char* fragmentShaderSource = "#version 330 core\n"
"out vec4 FragColor; in vec2 TexCoord; uniform sampler2D texture1; uniform vec3 color; uniform bool useTexture;\n"
"void main() { if(useTexture) { vec4 texColor = texture(texture1, TexCoord); if(texColor.a < 0.1) discard; FragColor = texColor; } else { FragColor = vec4(color, 1.0); } }";

// --- الدوال المساعدة ---
void mouse_callback(GLFWwindow* window, double xposIn, double yposIn) {
    float xpos = (float)xposIn; float ypos = (float)yposIn;
    if (firstMouse) { lastX = xpos; lastY = ypos; firstMouse = false; }
    float xoffset = xpos - lastX; float yoffset = lastY - ypos;
    lastX = xpos; lastY = ypos;
    playerYaw += xoffset * 0.15f;
    cameraPitch += yoffset * 0.15f;
    if (cameraPitch > 0.0f) cameraPitch = 0.0f; if (cameraPitch < -60.0f) cameraPitch = -60.0f;
}

void processInput(GLFWwindow* window) {
    float speed = 2.5f * deltaTime;
    glm::vec3 front(cos(glm::radians(playerYaw)), 0.0f, sin(glm::radians(playerYaw)));
    glm::vec3 walkFront = glm::normalize(front);
    glm::vec3 walkRight = glm::normalize(glm::cross(walkFront, glm::vec3(0, 1, 0)));
    glm::vec3 nextPos = playerPos;
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) nextPos += speed * walkFront;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) nextPos -= speed * walkFront;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) nextPos -= speed * walkRight;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) nextPos += speed * walkRight;
    float m = 0.25f;
    if (maze[(int)playerPos.z][(int)(nextPos.x + (nextPos.x > playerPos.x ? m : -m))] != 1) playerPos.x = nextPos.x;
    if (maze[(int)(nextPos.z + (nextPos.z > playerPos.z ? m : -m))][(int)playerPos.x] != 1) playerPos.z = nextPos.z;
}

unsigned int loadTexture(std::string path) {
    unsigned int textureID; glGenTextures(1, &textureID);
    int width, height, nrComponents;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(path.c_str(), &width, &height, &nrComponents, 0);
    if (data) {
        GLenum format = (nrComponents == 4) ? GL_RGBA : GL_RGB;
        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
        stbi_image_free(data);
    }
    return textureID;
}

void drawCube(glm::vec3 pos, glm::vec3 scale, glm::vec3 color, GLuint shader, bool isTextured) {
    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, pos);
    model = glm::scale(model, scale);
    glUniformMatrix4fv(glGetUniformLocation(shader, "model"), 1, GL_FALSE, glm::value_ptr(model));
    glUniform3fv(glGetUniformLocation(shader, "color"), 1, glm::value_ptr(color));
    glUniform1i(glGetUniformLocation(shader, "useTexture"), isTextured);
    glDrawArrays(GL_TRIANGLES, 0, 36);
}

int main() {
    if (!glfwInit()) return -1;
    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Anas Maze Final", NULL, NULL);
    if (!window) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glewInit();
    glEnable(GL_DEPTH_TEST);

    // Compilation Shaders
    unsigned int vs = glCreateShader(GL_VERTEX_SHADER); glShaderSource(vs, 1, &vertexShaderSource, NULL); glCompileShader(vs);
    unsigned int fs = glCreateShader(GL_FRAGMENT_SHADER); glShaderSource(fs, 1, &fragmentShaderSource, NULL); glCompileShader(fs);
    unsigned int shaderProgram = glCreateProgram(); glAttachShader(shaderProgram, vs); glAttachShader(shaderProgram, fs); glLinkProgram(shaderProgram);

    float vertices[] = {
        -0.5f,-0.5f,-0.5f,0,0,  0.5f,-0.5f,-0.5f,1,0,  0.5f, 0.5f,-0.5f,1,1,  0.5f, 0.5f,-0.5f,1,1, -0.5f, 0.5f,-0.5f,0,1, -0.5f,-0.5f,-0.5f,0,0,
        -0.5f,-0.5f, 0.5f,0,0,  0.5f,-0.5f, 0.5f,1,0,  0.5f, 0.5f, 0.5f,1,1,  0.5f, 0.5f, 0.5f,1,1, -0.5f, 0.5f, 0.5f,0,1, -0.5f,-0.5f, 0.5f,0,0,
        -0.5f, 0.5f, 0.5f,1,0, -0.5f, 0.5f,-0.5f,1,1, -0.5f,-0.5f,-0.5f,0,1, -0.5f,-0.5f,-0.5f,0,1, -0.5f,-0.5f, 0.5f,0,0, -0.5f, 0.5f, 0.5f,1,0,
         0.5f, 0.5f, 0.5f,1,0,  0.5f, 0.5f,-0.5f,1,1,  0.5f,-0.5f,-0.5f,0,1,  0.5f,-0.5f,-0.5f,0,1,  0.5f,-0.5f, 0.5f,0,0,  0.5f, 0.5f, 0.5f,1,0,
        -0.5f,-0.5f,-0.5f,0,1,  0.5f,-0.5f,-0.5f,1,1,  0.5f,-0.5f, 0.5f,1,0,  0.5f,-0.5f, 0.5f,1,0, -0.5f,-0.5f, 0.5f,0,0, -0.5f,-0.5f,-0.5f,0,1,
        -0.5f, 0.5f,-0.5f,0,1,  0.5f, 0.5f,-0.5f,1,1,  0.5f, 0.5f, 0.5f,1,0,  0.5f, 0.5f, 0.5f,1,0, -0.5f, 0.5f, 0.5f,0,0, -0.5f, 0.5f,-0.5f,0,1
    };

    unsigned int VAO, VBO; glGenVertexArrays(1, &VAO); glGenBuffers(1, &VBO);
    glBindVertexArray(VAO); glBindBuffer(GL_ARRAY_BUFFER, VBO); glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0); glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float))); glEnableVertexAttribArray(1);

    // التعديل للمسارات النسبية (Relative Paths)
    unsigned int wallTex = loadTexture("Assets/ww.jpg");
    unsigned int floorTex = loadTexture("Assets/ff.jpeg");
    unsigned int tokenTex = loadTexture("Assets/tt.png");

    while (!glfwWindowShouldClose(window)) {
        float currentFrame = (float)glfwGetTime(); deltaTime = currentFrame - lastFrame; lastFrame = currentFrame;
        processInput(window);

        int cz = (int)playerPos.z, cx = (int)playerPos.x;
        if (maze[cz][cx] == 2) {
            maze[cz][cx] = 0; tokensCollected++;
            std::string t = "Anas Maze | Tokens: " + std::to_string(tokensCollected) + "/4";
            glfwSetWindowTitle(window, t.c_str());

            if (tokensCollected >= tokensToWin) {
                // حل مشكلة الجمود: نقفل الشاشة بإيدنا ونطلع من اللوب
                glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
                glfwDestroyWindow(window);
                break;
            }
        }

        glClearColor(0.1f, 0.1f, 0.1f, 1.0f); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUseProgram(shaderProgram);

        glm::mat4 proj = glm::perspective(glm::radians(45.0f), 800.0f / 600.0f, 0.1f, 100.0f);
        glm::vec3 camDir(cos(glm::radians(playerYaw)) * cos(glm::radians(cameraPitch)), sin(glm::radians(cameraPitch)), sin(glm::radians(playerYaw)) * cos(glm::radians(cameraPitch)));
        glm::vec3 camPos = playerPos - (glm::normalize(camDir) * 2.5f) + glm::vec3(0, 0.5f, 0);
        glm::mat4 view = glm::lookAt(camPos, playerPos + glm::vec3(0, 0.4f, 0), glm::vec3(0, 1, 0));

        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(proj));
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));

        for (int y = 0; y < 10; y++) {
            for (int x = 0; x < 12; x++) {
                if (maze[y][x] == 1) {
                    glBindTexture(GL_TEXTURE_2D, wallTex);
                    drawCube(glm::vec3(x + 0.5f, 0.5f, y + 0.5f), glm::vec3(1.0f), glm::vec3(1), shaderProgram, true);
                }
                else {
                    glBindTexture(GL_TEXTURE_2D, floorTex);
                    drawCube(glm::vec3(x + 0.5f, -0.05f, y + 0.5f), glm::vec3(1.02f, 0.1f, 1.02f), glm::vec3(1), shaderProgram, true);
                }
                if (maze[y][x] == 2) {
                    glBindTexture(GL_TEXTURE_2D, tokenTex);
                    glm::mat4 model = glm::rotate(glm::translate(glm::mat4(1.0f), glm::vec3(x + 0.5f, 0.25f, y + 0.5f)), currentFrame * 2.0f, glm::vec3(0, 1, 0));
                    model = glm::scale(model, glm::vec3(0.4f));
                    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
                    glUniform1i(glGetUniformLocation(shaderProgram, "useTexture"), 1);
                    glDrawArrays(GL_TRIANGLES, 0, 36);
                }
            }
        }

        // رسم الشخصية المنسقة
        drawCube(playerPos + glm::vec3(0, 0.82f, 0), glm::vec3(0.2f), glm::vec3(1, 0.8f, 0.6f), shaderProgram, false);
        drawCube(playerPos + glm::vec3(0, 0.5f, 0), glm::vec3(0.28f, 0.45f, 0.15f), glm::vec3(0, 0.5f, 1), shaderProgram, false);
        drawCube(playerPos + glm::vec3(-0.21f, 0.5f, 0), glm::vec3(0.1f, 0.45f, 0.1f), glm::vec3(0, 0.4f, 0.9f), shaderProgram, false);
        drawCube(playerPos + glm::vec3(0.21f, 0.5f, 0), glm::vec3(0.1f, 0.45f, 0.1f), glm::vec3(0, 0.4f, 0.9f), shaderProgram, false);
        drawCube(playerPos + glm::vec3(-0.08f, 0.15f, 0), glm::vec3(0.12f, 0.3f, 0.12f), glm::vec3(0, 0, 0.5f), shaderProgram, false);
        drawCube(playerPos + glm::vec3(0.08f, 0.15f, 0), glm::vec3(0.12f, 0.3f, 0.12f), glm::vec3(0, 0, 0.5f), shaderProgram, false);

        glfwSwapBuffers(window); glfwPollEvents();
    }

    // --- قسم التيرمنال بعد إغلاق اللعبة ---
    std::cout << "\n========================================\n";
    std::cout << "   CONGRATULATIONS ANAS! YOU WON!\n";
    std::cout << "   ALL 4 TOKENS COLLECTED SUCCESSFULLY.\n";
    std::cout << "========================================\n";
    std::cout << "Press ENTER to close the terminal..." << std::endl;

    // الانتظار حتى يضغط المستخدم Enter
    std::cin.clear();
    std::cin.ignore(10000, '\n');
    std::cin.get();

    glfwTerminate(); return 0;
}
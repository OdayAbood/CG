#include <iostream>
#include <vector>
#include <cmath>

#define GLEW_STATIC
#include <GL/glew.h>
#include <GLFW/glfw3.h>

// إعدادات النافذة
const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

// ========== 1. المظللات (Shaders) ==========
const char* vertexShaderSource = "#version 330 core\n"
"layout (location = 0) in vec3 aPos;\n"
"uniform mat4 model;\n"
"uniform mat4 view;\n"
"uniform mat4 projection;\n"
"void main() {\n"
"   gl_Position = projection * view * model * vec4(aPos, 1.0);\n"
"}\0";

const char* fragmentShaderSource = "#version 330 core\n"
"out vec4 FragColor;\n"
"uniform vec4 objectColor;\n"
"void main() {\n"
"   FragColor = objectColor;\n"
"}\n\0";

// ========== 2. المتغيرات العامة ==========
float doorAngle = 0.0f;
float targetAngle = 0.0f;
float animationSpeed = 120.0f;
bool isAnimating = false;
bool isOpen = false;
double lastTime = 0.0;

unsigned int shaderProgram;
unsigned int doorVAO, doorVBO;
unsigned int frameVAO, frameVBO;

// مواقع Uniforms
unsigned int colorLoc, modelLoc, viewLoc, projLoc;

// ========== 3. دوال المساعدة للرياضيات (بديل بسيط لـ GLM) ==========

void setPerspective(float fov, float aspect, float near, float far, float* m) {
    float f = 1.0f / tanf(fov * 0.5f * 3.14159f / 180.0f);
    for(int i=0; i<16; i++) m[i] = 0;
    m[0] = f / aspect; m[5] = f; m[10] = (far + near) / (near - far);
    m[11] = -1.0f; m[14] = (2.0f * far * near) / (near - far);
}

// ========== 4. معالجة الأحداث والتحريك ==========

void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (key == GLFW_KEY_W && action == GLFW_PRESS) {
        isOpen = !isOpen;
        targetAngle = isOpen ? 90.0f : 0.0f;
        isAnimating = true;
    }
}

void updateDoorState() {
    double currentTime = glfwGetTime();
    float deltaTime = static_cast<float>(currentTime - lastTime);
    lastTime = currentTime;

    if (!isAnimating) return;
    
    if (doorAngle < targetAngle) {
        doorAngle += animationSpeed * deltaTime;
        if (doorAngle >= targetAngle) { doorAngle = targetAngle; isAnimating = false; }
    } else if (doorAngle > targetAngle) {
        doorAngle -= animationSpeed * deltaTime;
        if (doorAngle <= targetAngle) { doorAngle = targetAngle; isAnimating = false; }
    }
}

// ========== 5. إنشاء البيانات (استخدام المثلثات) ==========

void createData() {
    // بيانات الباب (36 رأساً لتكوين مكعب باستخدام المثلثات)
    float doorVertices[] = {
        // الأمام          // الخلف
        0,0,0.05, 0.5,0,0.05, 0.5,1,0.05,  0.5,1,0.05, 0,1,0.05, 0,0,0.05,
        0,0,-.05, 0.5,0,-.05, 0.5,1,-.05,  0.5,1,-.05, 0,1,-.05, 0,0,-.05,
        // الجوانب والأسفل والأعلى... (للاختصار سنركز على الأوجه الرئيسية)
        0,0,-.05, 0,0,0.05, 0,1,0.05,     0,1,0.05, 0,1,-.05, 0,0,-.05,
        0.5,0,-.05, 0.5,0,0.05, 0.5,1,0.05, 0.5,1,0.05, 0.5,1,-.05, 0.5,0,-.05
    };

    glGenVertexArrays(1, &doorVAO);
    glGenBuffers(1, &doorVBO);
    glBindVertexArray(doorVAO);
    glBindBuffer(GL_ARRAY_BUFFER, doorVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(doorVertices), doorVertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // الإطار (خطوط)
    float frameVertices[] = {
        -0.01f, 0.0f, 0.0f,  0.51f, 0.0f, 0.0f,
         0.51f, 0.0f, 0.0f,  0.51f, 1.01f, 0.0f,
         0.51f, 1.01f, 0.0f, -0.01f, 1.01f, 0.0f,
        -0.01f, 1.01f, 0.0f, -0.01f, 0.0f, 0.0f
    };
    glGenVertexArrays(1, &frameVAO);
    glGenBuffers(1, &frameVBO);
    glBindVertexArray(frameVAO);
    glBindBuffer(GL_ARRAY_BUFFER, frameVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(frameVertices), frameVertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
}

// ========== 6. الدالة الرئيسية ==========

int main() {
    if (!glfwInit()) return -1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "3D Door - Press W", NULL, NULL);
    if (!window) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glfwSetKeyCallback(window, keyCallback);

    glewExperimental = GL_TRUE;
    glewInit();

    // بناء الشيدر
    unsigned int vs = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vs, 1, &vertexShaderSource, NULL);
    glCompileShader(vs);
    unsigned int fs = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fs, 1, &fragmentShaderSource, NULL);
    glCompileShader(fs);
    shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vs); glAttachShader(shaderProgram, fs);
    glLinkProgram(shaderProgram);

    createData();
    glEnable(GL_DEPTH_TEST);

    colorLoc = glGetUniformLocation(shaderProgram, "objectColor");
    modelLoc = glGetUniformLocation(shaderProgram, "model");
    viewLoc  = glGetUniformLocation(shaderProgram, "view");
    projLoc  = glGetUniformLocation(shaderProgram, "projection");

    lastTime = glfwGetTime();

    while (!glfwWindowShouldClose(window)) {
        updateDoorState();
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(shaderProgram);

        // مصفوفة الإسقاط والكاميرا
        float proj[16];
        setPerspective(45.0f, (float)SCR_WIDTH/SCR_HEIGHT, 0.1f, 100.0f, proj);
        glUniformMatrix4fv(projLoc, 1, GL_FALSE, proj);

        float view[16] = { 1,0,0,0, 0,1,0,0, 0,0,1,0, 0,-0.5f,-2.5f,1 }; // إزاحة الكاميرا للخلف وللأسفل قليلاً
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, view);

        // 1. رسم الإطار
        float modelFrame[16] = { 1,0,0,0, 0,1,0,0, 0,0,1,0, -0.25f,0,0,1 }; // توسيط الإطار
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, modelFrame);
        glUniform4f(colorLoc, 1.0f, 1.0f, 1.0f, 1.0f);
        glBindVertexArray(frameVAO);
        glDrawArrays(GL_LINES, 0, 8);

        // 2. رسم الباب مع التدوير
        float rad = doorAngle * 3.14159f / 180.0f;
        float c = cosf(rad), s = sinf(rad);
        // مصفوفة تدوير حول محور Y مع إزاحة التوسيط
        float modelDoor[16] = { 
            c, 0, -s, 0, 
            0, 1, 0, 0, 
            s, 0, c, 0, 
            -0.25f, 0, 0, 1 
        };
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, modelDoor);
        glUniform4f(colorLoc, 0.6f, 0.3f, 0.1f, 1.0f);
        glBindVertexArray(doorVAO);
        glDrawArrays(GL_TRIANGLES, 0, 24);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
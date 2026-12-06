#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/quaternion.hpp>

#include <iostream>
#include <vector>
#include <string>
#include <cmath>

// ======================= Shader 类 =======================
class Shader {
public:
    unsigned int ID;
    Shader(const char* vsCode, const char* fsCode) {
        unsigned int vs = compile(GL_VERTEX_SHADER, vsCode);
        unsigned int fs = compile(GL_FRAGMENT_SHADER, fsCode);
        ID = glCreateProgram();
        glAttachShader(ID, vs);
        glAttachShader(ID, fs);
        glLinkProgram(ID);
        int success;
        glGetProgramiv(ID, GL_LINK_STATUS, &success);
        if (!success) {
            char info[1024];
            glGetProgramInfoLog(ID, 1024, NULL, info);
            std::cerr << "Shader Link Error: " << info << std::endl;
        }
        glDeleteShader(vs);
        glDeleteShader(fs);
    }
    void use() { glUseProgram(ID); }
    void setMat4(const std::string& name, const glm::mat4& mat) const {
        glUniformMatrix4fv(glGetUniformLocation(ID, name.c_str()), 1, GL_FALSE, glm::value_ptr(mat));
    }
    void setVec3(const std::string& name, const glm::vec3& v) const {
        glUniform3fv(glGetUniformLocation(ID, name.c_str()), 1, glm::value_ptr(v));
    }
    void setVec4(const std::string& name, const glm::vec4& v) const {
        glUniform4fv(glGetUniformLocation(ID, name.c_str()), 1, glm::value_ptr(v));
    }
    void setFloat(const std::string& name, float v) const {
        glUniform1f(glGetUniformLocation(ID, name.c_str()), v);
    }
private:
    unsigned int compile(unsigned int type, const char* src) {
        unsigned int shader = glCreateShader(type);
        glShaderSource(shader, 1, &src, NULL);
        glCompileShader(shader);
        int success;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
        if (!success) {
            char info[1024];
            glGetShaderInfoLog(shader, 1024, NULL, info);
            std::cerr << "Shader Compile Error: " << info << std::endl;
        }
        return shader;
    }
};

// ======================= 立方体网格 =======================
class Cube {
public:
    unsigned int VAO, VBO;

    Cube() {
        float vertices[] = {
            // positions          // normals           // colors
            // 前面 (红色)
            -0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  1.0f, 0.3f, 0.3f,
             0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  1.0f, 0.3f, 0.3f,
             0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  1.0f, 0.3f, 0.3f,
             0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  1.0f, 0.3f, 0.3f,
            -0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  1.0f, 0.3f, 0.3f,
            -0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  1.0f, 0.3f, 0.3f,
            // 后面 (绿色)
            -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.3f, 1.0f, 0.3f,
             0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.3f, 1.0f, 0.3f,
             0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.3f, 1.0f, 0.3f,
             0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.3f, 1.0f, 0.3f,
            -0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.3f, 1.0f, 0.3f,
            -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.3f, 1.0f, 0.3f,
            // 左面 (蓝色)
            -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  0.3f, 0.3f, 1.0f,
            -0.5f,  0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  0.3f, 0.3f, 1.0f,
            -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  0.3f, 0.3f, 1.0f,
            -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  0.3f, 0.3f, 1.0f,
            -0.5f, -0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  0.3f, 0.3f, 1.0f,
            -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  0.3f, 0.3f, 1.0f,
            // 右面 (黄色)
             0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  1.0f, 1.0f, 0.3f,
             0.5f,  0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  1.0f, 1.0f, 0.3f,
             0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  1.0f, 1.0f, 0.3f,
             0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  1.0f, 1.0f, 0.3f,
             0.5f, -0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  1.0f, 1.0f, 0.3f,
             0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  1.0f, 1.0f, 0.3f,
             // 底面 (青色)
             -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  0.3f, 1.0f, 1.0f,
              0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  0.3f, 1.0f, 1.0f,
              0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  0.3f, 1.0f, 1.0f,
              0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  0.3f, 1.0f, 1.0f,
             -0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  0.3f, 1.0f, 1.0f,
             -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  0.3f, 1.0f, 1.0f,
             // 顶面 (紫色)
             -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  1.0f, 0.3f, 1.0f,
              0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  1.0f, 0.3f, 1.0f,
              0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  1.0f, 0.3f, 1.0f,
              0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  1.0f, 0.3f, 1.0f,
             -0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  1.0f, 0.3f, 1.0f,
             -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  1.0f, 0.3f, 1.0f,
        };

        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 9 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 9 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 9 * sizeof(float), (void*)(6 * sizeof(float)));
        glEnableVertexAttribArray(2);
        glBindVertexArray(0);
    }

    void Draw() {
        glBindVertexArray(VAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);
        glBindVertexArray(0);
    }

    ~Cube() {
        glDeleteVertexArrays(1, &VAO);
        glDeleteBuffers(1, &VBO);
    }
};

// ======================= 路径点结构 =======================
struct PathPoint {
    glm::vec3 position;
    glm::quat orientation;
};

// ======================= 动画模式枚举 =======================
enum AnimationMode {
    MODE_TRANSLATION_ONLY = 0,    // 仅平移
    MODE_ROTATION_ONLY = 1,       // 仅旋转
    MODE_TRANSLATION_ROTATION = 2, // 平移+旋转
    MODE_MULTI_POINT = 3,         // 多点路径
    MODE_SPIRAL = 4               // 螺旋路径
};

// ======================= 动画控制器 =======================
class AnimationController {
public:
    // 路径点
    std::vector<PathPoint> pathPoints;

    // 当前状态
    glm::vec3 currentPosition;
    glm::quat currentOrientation;

    // 动画参数
    float t = 0.0f;
    float animationSpeed = 0.3f;
    bool isPlaying = false;
    bool isPaused = false;
    bool useSlerpInterpolation = true;
    bool loopAnimation = false;

    int currentSegment = 0;

    // 动画模式
    AnimationMode currentMode = MODE_TRANSLATION_ROTATION;

    AnimationController() {
        setupTranslationRotation();
        reset();
    }

    // ========== 模式1:  仅平移 ==========
    void setupTranslationOnly() {
        pathPoints.clear();
        currentMode = MODE_TRANSLATION_ONLY;

        // 起始点：左侧
        PathPoint start;
        start.position = glm::vec3(-4.0f, 0.0f, 0.0f);
        start.orientation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f); // 无旋转
        pathPoints.push_back(start);

        // 终止点：右侧
        PathPoint end;
        end.position = glm::vec3(4.0f, 0.0f, 0.0f);
        end.orientation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f); // 无旋转
        pathPoints.push_back(end);

        std::cout << "\n>>> [模式1] 仅平移演示 (Translation Only)\n";
        std::cout << "    起始位置:  (-4, 0, 0)\n";
        std::cout << "    终止位置: (4, 0, 0)\n";
        std::cout << "    姿态保持不变，仅展示平滑平移\n\n";
    }

    // ========== 模式2: 仅旋转 ==========
    void setupRotationOnly() {
        pathPoints.clear();
        currentMode = MODE_ROTATION_ONLY;

        // 起始点：原点，无旋转
        PathPoint start;
        start.position = glm::vec3(0.0f, 0.0f, 0.0f);
        start.orientation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
        pathPoints.push_back(start);

        // 终止点：原点，绕(1,1,1)轴旋转180度
        PathPoint end;
        end.position = glm::vec3(0.0f, 0.0f, 0.0f);
        end.orientation = glm::angleAxis(glm::radians(180.0f),
            glm::normalize(glm::vec3(1.0f, 1.0f, 1.0f)));
        pathPoints.push_back(end);

        std::cout << "\n>>> [模式2] 仅旋转演示 (Rotation Only)\n";
        std::cout << "    位置固定在原点\n";
        std::cout << "    起始姿态: 无旋转\n";
        std::cout << "    终止姿态: 绕(1,1,1)轴旋转180度\n\n";
    }

    // ========== 模式3: 平移+旋转 ==========
    void setupTranslationRotation() {
        pathPoints.clear();
        currentMode = MODE_TRANSLATION_ROTATION;

        // 起始点
        PathPoint start;
        start.position = glm::vec3(-4.0f, -1.0f, 0.0f);
        start.orientation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
        pathPoints.push_back(start);

        // 终止点
        PathPoint end;
        end.position = glm::vec3(4.0f, 1.0f, 0.0f);
        end.orientation = glm::angleAxis(glm::radians(180.0f),
            glm::normalize(glm::vec3(0.0f, 1.0f, 0.0f)));
        pathPoints.push_back(end);

        std::cout << "\n>>> [模式3] 平移+旋转演示 (Translation + Rotation)\n";
        std::cout << "    起始位置: (-4, -1, 0), 无旋转\n";
        std::cout << "    终止位置: (4, 1, 0), 绕Y轴旋转180度\n";
        std::cout << "    同时进行平滑平移和四元数插值旋转\n\n";
    }

    // ========== 模式4: 多点路径 ==========
    void setupMultiPointPath() {
        pathPoints.clear();
        currentMode = MODE_MULTI_POINT;

        // 起始点
        PathPoint p0;
        p0.position = glm::vec3(-3.0f, -1.5f, 0.0f);
        p0.orientation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
        pathPoints.push_back(p0);

        // 中间点1
        PathPoint p1;
        p1.position = glm::vec3(0.0f, 2.0f, 0.0f);
        p1.orientation = glm::angleAxis(glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        pathPoints.push_back(p1);

        // 中间点2
        PathPoint p2;
        p2.position = glm::vec3(2.0f, 0.0f, 1.0f);
        p2.orientation = glm::angleAxis(glm::radians(90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
        pathPoints.push_back(p2);

        // 终止点
        PathPoint p3;
        p3.position = glm::vec3(3.0f, -1.5f, 0.0f);
        p3.orientation = glm::angleAxis(glm::radians(180.0f), glm::vec3(0.0f, 0.0f, 1.0f));
        pathPoints.push_back(p3);

        std::cout << "\n>>> [模式4] 多点路径演示 (Multi-Point Path)\n";
        std::cout << "    4个路径点，经过多个中间姿态\n\n";
    }

    // ========== 模式5: 螺旋路径 ==========
    void setupSpiralPath() {
        pathPoints.clear();
        currentMode = MODE_SPIRAL;
        int numPoints = 8;

        for (int i = 0; i < numPoints; i++) {
            PathPoint p;
            float angle = (float)i / (numPoints - 1) * glm::two_pi<float>();
            float radius = 2.0f;
            float height = -2.0f + 4.0f * (float)i / (numPoints - 1);

            p.position = glm::vec3(radius * cos(angle), height, radius * sin(angle));
            p.orientation = glm::angleAxis(angle * 2.0f, glm::vec3(0.0f, 1.0f, 0.0f));
            pathPoints.push_back(p);
        }

        std::cout << "\n>>> [模式5] 螺旋路径演示 (Spiral Path)\n";
        std::cout << "    8个路径点形成螺旋上升轨迹\n\n";
    }

    void reset() {
        t = 0.0f;
        currentSegment = 0;
        isPlaying = false;
        isPaused = false;
        if (!pathPoints.empty()) {
            currentPosition = pathPoints[0].position;
            currentOrientation = pathPoints[0].orientation;
        }
    }

    void play() {
        if (isPaused) {
            isPaused = false;
            isPlaying = true;
        }
        else {
            reset();
            isPlaying = true;
        }
    }

    void pause() {
        if (isPlaying) {
            isPaused = true;
            isPlaying = false;
        }
    }

    void stop() {
        reset();
    }

    // 缓动函数：smoothstep
    float smoothstep(float t) {
        return t * t * (3.0f - 2.0f * t);
    }

    void update(float deltaTime) {
        if (!isPlaying || pathPoints.size() < 2) return;

        t += deltaTime * animationSpeed;

        float totalProgress = t;
        int numSegments = (int)pathPoints.size() - 1;

        if (totalProgress >= 1.0f) {
            if (loopAnimation) {
                totalProgress = 0.0f;
                t = 0.0f;
            }
            else {
                totalProgress = 1.0f;
                isPlaying = false;
                currentSegment = numSegments - 1;
            }
        }

        // 确定当前段和段内进度
        float segmentProgress = totalProgress * numSegments;
        currentSegment = (int)segmentProgress;
        if (currentSegment >= numSegments) currentSegment = numSegments - 1;
        float localT = segmentProgress - currentSegment;

        // 获取当前段的起点和终点
        PathPoint& p0 = pathPoints[currentSegment];
        PathPoint& p1 = pathPoints[currentSegment + 1];

        // 应用smoothstep缓动，使运动更平滑
        float smoothT = smoothstep(localT);

        // 位置插值 - 平滑平移
        currentPosition = glm::mix(p0.position, p1.position, smoothT);

        // 四元数插值 - 平滑旋转
        if (useSlerpInterpolation) {
            currentOrientation = glm::slerp(p0.orientation, p1.orientation, smoothT);
        }
        else {
            const glm::quat endpoint = glm::dot(p0.orientation, p1.orientation) < 0.0f
                ? -p1.orientation : p1.orientation;
            currentOrientation = glm::normalize(glm::lerp(p0.orientation, endpoint, smoothT));
        }
    }

    glm::mat4 getModelMatrix() {
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, currentPosition);
        model *= glm::toMat4(currentOrientation);
        return model;
    }

    glm::mat4 getStartModelMatrix() {
        if (pathPoints.empty()) return glm::mat4(1.0f);
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, pathPoints[0].position);
        model *= glm::toMat4(pathPoints[0].orientation);
        return model;
    }

    glm::mat4 getEndModelMatrix() {
        if (pathPoints.empty()) return glm::mat4(1.0f);
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, pathPoints.back().position);
        model *= glm::toMat4(pathPoints.back().orientation);
        return model;
    }

    const char* getModeName() {
        switch (currentMode) {
        case MODE_TRANSLATION_ONLY:  return "Translation Only";
        case MODE_ROTATION_ONLY: return "Rotation Only";
        case MODE_TRANSLATION_ROTATION: return "Trans+Rot";
        case MODE_MULTI_POINT: return "Multi-Point Path";
        case MODE_SPIRAL: return "Spiral Path";
        default: return "Unknown";
        }
    }

    float getProgress() { return t; }
};

// ======================= 坐标轴绘制 =======================
class CoordinateAxes {
public:
    unsigned int VAO, VBO;

    CoordinateAxes() {
        float vertices[] = {
            // X轴 (红色)
            -6.0f, 0.0f, 0.0f,  1.0f, 0.0f, 0.0f,
             6.0f, 0.0f, 0.0f,  1.0f, 0.0f, 0.0f,
             // Y轴 (绿色)
             0.0f, -4.0f, 0.0f,  0.0f, 1.0f, 0.0f,
             0.0f,  4.0f, 0.0f,  0.0f, 1.0f, 0.0f,
             // Z轴 (蓝色)
             0.0f, 0.0f, -4.0f,  0.0f, 0.0f, 1.0f,
             0.0f, 0.0f,  4.0f,  0.0f, 0.0f, 1.0f,
        };

        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);
        glBindVertexArray(0);
    }

    void Draw() {
        glBindVertexArray(VAO);
        glLineWidth(1.5f);
        glDrawArrays(GL_LINES, 0, 6);
        glBindVertexArray(0);
    }

    ~CoordinateAxes() {
        glDeleteVertexArrays(1, &VAO);
        glDeleteBuffers(1, &VBO);
    }
};

// ======================= 路径线绘制 =======================
class PathRenderer {
public:
    unsigned int VAO, VBO;
    int vertexCount = 0;

    PathRenderer() {
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
    }

    void updatePath(const std::vector<PathPoint>& pathPoints) {
        if (pathPoints.size() < 2) return;

        std::vector<float> vertices;
        int segments = 50;
        for (int i = 0; i < (int)pathPoints.size() - 1; i++) {
            for (int j = 0; j <= segments; j++) {
                float t = (float)j / segments;
                glm::vec3 pos = glm::mix(pathPoints[i].position, pathPoints[i + 1].position, t);
                vertices.push_back(pos.x);
                vertices.push_back(pos.y);
                vertices.push_back(pos.z);
                float totalT = ((float)i + t) / (pathPoints.size() - 1);
                vertices.push_back(totalT);
                vertices.push_back(1.0f - totalT);
                vertices.push_back(0.3f);
            }
        }

        vertexCount = (int)vertices.size() / 6;

        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_DYNAMIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);
        glBindVertexArray(0);
    }

    void Draw() {
        if (vertexCount == 0) return;
        glBindVertexArray(VAO);
        glLineWidth(3.0f);
        glDrawArrays(GL_LINE_STRIP, 0, vertexCount);
        glBindVertexArray(0);
    }

    ~PathRenderer() {
        glDeleteVertexArrays(1, &VAO);
        glDeleteBuffers(1, &VBO);
    }
};

// ======================= 运动轨迹记录器 =======================
class TrailRenderer {
public:
    unsigned int VAO, VBO;
    std::vector<glm::vec3> positions;
    int maxPositions = 500;

    TrailRenderer() {
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
    }

    void addPosition(const glm::vec3& pos) {
        positions.push_back(pos);
        if ((int)positions.size() > maxPositions) {
            positions.erase(positions.begin());
        }
        updateBuffer();
    }

    void clear() {
        positions.clear();
    }

    void updateBuffer() {
        if (positions.empty()) return;

        std::vector<float> vertices;
        for (size_t i = 0; i < positions.size(); i++) {
            float t = (float)i / positions.size();
            vertices.push_back(positions[i].x);
            vertices.push_back(positions[i].y);
            vertices.push_back(positions[i].z);
            // 颜色渐变：暗蓝 -> 亮蓝
            vertices.push_back(0.2f + 0.6f * t);
            vertices.push_back(0.4f + 0.4f * t);
            vertices.push_back(1.0f);
        }

        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_DYNAMIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);
        glBindVertexArray(0);
    }

    void Draw() {
        if (positions.size() < 2) return;
        glBindVertexArray(VAO);
        glLineWidth(2.0f);
        glDrawArrays(GL_LINE_STRIP, 0, (GLsizei)positions.size());
        glBindVertexArray(0);
    }

    ~TrailRenderer() {
        glDeleteVertexArrays(1, &VAO);
        glDeleteBuffers(1, &VBO);
    }
};

// ======================= 全局变量 =======================
unsigned int SCR_WIDTH = 1280, SCR_HEIGHT = 800;
AnimationController* animController = nullptr;
PathRenderer* pathRenderer = nullptr;
TrailRenderer* trailRenderer = nullptr;

bool showStartEnd = true;
bool showPath = true;
bool showAxes = true;
bool showTrail = true;

float cameraDistance = 12.0f;
float cameraYaw = 30.0f;
float cameraPitch = 20.0f;
glm::vec3 cameraTarget(0.0f, 0.0f, 0.0f);

bool leftMousePressed = false;
double lastX, lastY;

// ======================= 着色器源码 =======================
const char* vertexShaderSrc = R"glsl(
#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec3 aColor;

out vec3 FragPos;
out vec3 Normal;
out vec3 Color;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main() {
    FragPos = vec3(model * vec4(aPos, 1.0));
    Normal = mat3(transpose(inverse(model))) * aNormal;
    Color = aColor;
    gl_Position = projection * view * vec4(FragPos, 1.0);
}
)glsl";

const char* fragmentShaderSrc = R"glsl(
#version 330 core
in vec3 FragPos;
in vec3 Normal;
in vec3 Color;

out vec4 FragColor;

uniform vec3 lightPos;
uniform vec3 viewPos;
uniform float alpha;
uniform vec3 overrideColor;
uniform bool useOverrideColor;

void main() {
    vec3 baseColor = useOverrideColor ? overrideColor : Color;
    
    vec3 ambient = 0.3 * baseColor;
    
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(lightPos - FragPos);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = diff * baseColor;
    
    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32.0);
    vec3 specular = 0.5 * spec * vec3(1.0);
    
    vec3 result = ambient + diffuse + specular;
    FragColor = vec4(result, alpha);
}
)glsl";

const char* simpleVS = R"glsl(
#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aColor;
out vec3 Color;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
void main() {
    Color = aColor;
    gl_Position = projection * view * model * vec4(aPos, 1.0);
}
)glsl";

const char* simpleFS = R"glsl(
#version 330 core
in vec3 Color;
out vec4 FragColor;
void main() {
    FragColor = vec4(Color, 1.0);
}
)glsl";

// ======================= 回调函数 =======================
void framebufferSizeCallback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
    SCR_WIDTH = width;
    SCR_HEIGHT = height;
}

void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        leftMousePressed = (action == GLFW_PRESS);
        glfwGetCursorPos(window, &lastX, &lastY);
    }
}

void cursorPosCallback(GLFWwindow* window, double xpos, double ypos) {
    if (leftMousePressed) {
        float dx = (float)(xpos - lastX) * 0.5f;
        float dy = (float)(ypos - lastY) * 0.5f;
        cameraYaw += dx;
        cameraPitch += dy;
        if (cameraPitch > 89.0f) cameraPitch = 89.0f;
        if (cameraPitch < -89.0f) cameraPitch = -89.0f;
        lastX = xpos;
        lastY = ypos;
    }
}

void scrollCallback(GLFWwindow* window, double xoffset, double yoffset) {
    cameraDistance -= (float)yoffset * 0.5f;
    if (cameraDistance < 3.0f) cameraDistance = 3.0f;
    if (cameraDistance > 30.0f) cameraDistance = 30.0f;
}

void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (action == GLFW_PRESS) {
        switch (key) {
        case GLFW_KEY_ESCAPE:
            glfwSetWindowShouldClose(window, true);
            break;
        case GLFW_KEY_SPACE:
            if (animController->isPlaying) {
                animController->pause();
            }
            else {
                if (animController->t >= 1.0f || animController->t == 0.0f) {
                    trailRenderer->clear();
                }
                animController->play();
            }
            break;
        case GLFW_KEY_R:
            animController->reset();
            trailRenderer->clear();
            break;

            // ===== 模式切换 =====
        case GLFW_KEY_1:
            animController->setupTranslationOnly();
            animController->reset();
            trailRenderer->clear();
            pathRenderer->updatePath(animController->pathPoints);
            break;
        case GLFW_KEY_2:
            animController->setupRotationOnly();
            animController->reset();
            trailRenderer->clear();
            pathRenderer->updatePath(animController->pathPoints);
            break;
        case GLFW_KEY_3:
            animController->setupTranslationRotation();
            animController->reset();
            trailRenderer->clear();
            pathRenderer->updatePath(animController->pathPoints);
            break;
        case GLFW_KEY_4:
            animController->setupMultiPointPath();
            animController->reset();
            trailRenderer->clear();
            pathRenderer->updatePath(animController->pathPoints);
            break;
        case GLFW_KEY_5:
            animController->setupSpiralPath();
            animController->reset();
            trailRenderer->clear();
            pathRenderer->updatePath(animController->pathPoints);
            break;

            // ===== 显示控制 =====
        case GLFW_KEY_S:
            showStartEnd = !showStartEnd;
            std::cout << "Show Start/End: " << (showStartEnd ? "ON" : "OFF") << "\n";
            break;
        case GLFW_KEY_P:
            showPath = !showPath;
            std::cout << "Show Path: " << (showPath ? "ON" : "OFF") << "\n";
            break;
        case GLFW_KEY_A:
            showAxes = !showAxes;
            std::cout << "Show Axes: " << (showAxes ? "ON" : "OFF") << "\n";
            break;
        case GLFW_KEY_T:
            showTrail = !showTrail;
            std::cout << "Show Trail:  " << (showTrail ? "ON" : "OFF") << "\n";
            break;

            // ===== 参数调节 =====
        case GLFW_KEY_I:
            animController->useSlerpInterpolation = !animController->useSlerpInterpolation;
            std::cout << "Interpolation: " << (animController->useSlerpInterpolation ? "SLERP" : "LERP") << "\n";
            break;
        case GLFW_KEY_L:
            animController->loopAnimation = !animController->loopAnimation;
            std::cout << "Loop:  " << (animController->loopAnimation ? "ON" : "OFF") << "\n";
            break;
        case GLFW_KEY_UP:
            animController->animationSpeed += 0.1f;
            if (animController->animationSpeed > 2.0f) animController->animationSpeed = 2.0f;
            std::cout << "Speed: " << animController->animationSpeed << "\n";
            break;
        case GLFW_KEY_DOWN:
            animController->animationSpeed -= 0.1f;
            if (animController->animationSpeed < 0.1f) animController->animationSpeed = 0.1f;
            std::cout << "Speed: " << animController->animationSpeed << "\n";
            break;

        case GLFW_KEY_H:
            std::cout << "\n";
            std::cout << "╔════════════════════════════════════════════════════════════════╗\n";
            std::cout << "║                    控制说明 / Help                             ║\n";
            std::cout << "╠════════════════════════════════════════════════════════════════╣\n";
            std::cout << "║  [SPACE]   播放/暂停动画                                       ║\n";
            std::cout << "║  [R]       重置动画                                            ║\n";
            std::cout << "╠════════════════════════════════════════════════════════════════╣\n";
            std::cout << "║  [1]       仅平移模式 - Translation Only            ║\n";
            std::cout << "║  [2]       仅旋转模式 - Rotation Only                          ║\n";
            std::cout << "║  [3]       平移+旋转模式 - Trans + Rotation         ║\n";
            std::cout << "║  [4]       多点路径模式 - Multi-Point Path                     ║\n";
            std::cout << "║  [5]       螺旋路径模式 - Spiral Path                          ║\n";
            std::cout << "╠════════════════════════════════════════════════════════════════╣\n";
            std::cout << "║  [S]       显示/隐藏起始终止姿态                               ║\n";
            std::cout << "║  [P]       显示/隐藏路径                                       ║\n";
            std::cout << "║  [T]       显示/隐藏运动轨迹                                   ║\n";
            std::cout << "║  [A]       显示/隐藏坐标轴                                     ║\n";
            std::cout << "╠════════════════════════════════════════════════════════════════╣\n";
            std::cout << "║  [I]       切换插值方式 (SLERP/LERP)                           ║\n";
            std::cout << "║  [L]       循环播放开关                                        ║\n";
            std::cout << "║  [UP/DOWN] 调节动画速度                                        ║\n";
            std::cout << "╠════════════════════════════════════════════════════════════════╣\n";
            std::cout << "║  鼠标拖动  旋转相机                                            ║\n";
            std::cout << "║  滚轮      缩放                                                ║\n";
            std::cout << "║  [ESC]     退出                                                ║\n";
            std::cout << "╚════════════════════════════════════════════════════════════════╝\n\n";
            break;
        }
    }
}

glm::vec3 getCameraPosition() {
    float x = cameraDistance * cos(glm::radians(cameraPitch)) * sin(glm::radians(cameraYaw));
    float y = cameraDistance * sin(glm::radians(cameraPitch));
    float z = cameraDistance * cos(glm::radians(cameraPitch)) * cos(glm::radians(cameraYaw));
    return cameraTarget + glm::vec3(x, y, z);
}

void printInstructions() {
    std::cout << "\n";
    std::cout << "╔══════════════════════════════════════════════���═════════════════╗\n";
    std::cout << "║       四元数平滑旋转演示 - Quaternion Smooth Rotation          ║\n";
    std::cout << "╠════════════════════════════════════════════════════════════════╣\n";
    std::cout << "║                                                                ║\n";
    std::cout << "║   实验评分要求:                                                 ║\n";
    std::cout << "║   1) 正确定义起始和终止姿态并显示                       ║\n";
    std::cout << "║   2) 能够平滑地由起始到终止位置的平移 -> 按[1]          ║\n";
    std::cout << "║   3) 由起始到终止位姿平滑旋转和平移   -> 按[3]          ║\n";
    std::cout << "║   4) 交互界面 (10分)                         -> 按[H]查看      ║\n";
    std::cout << "║                                                                ║\n";
    std::cout << "╠════════════════════════════════════════════════════════════════╣\n";
    std::cout << "║  按 [SPACE] 开始动画    按 [H] 查看所有控制                    ║\n";
    std::cout << "║  按 [1] 切换到仅平移模式                           ║\n";
    std::cout << "║  按 [3] 切换到平移+旋转模式                        ║\n";
    std::cout << "╚════════════════════════════════════════════════════════════════╝\n";
    std::cout << "\n";
}

// ======================= 主函数 =======================
int main() {
    printInstructions();

    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW\n";
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT,
        "Quaternion Rotation - Press [1] for Translation | [3] for Trans+Rot | [H] Help", NULL, NULL);
    if (!window) {
        std::cerr << "Failed to create window\n";
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetCursorPosCallback(window, cursorPosCallback);
    glfwSetScrollCallback(window, scrollCallback);
    glfwSetKeyCallback(window, keyCallback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to initialize GLAD\n";
        return -1;
    }

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    Shader mainShader(vertexShaderSrc, fragmentShaderSrc);
    Shader simpleShader(simpleVS, simpleFS);

    Cube cube;
    CoordinateAxes axes;
    pathRenderer = new PathRenderer();
    trailRenderer = new TrailRenderer();

    animController = new AnimationController();
    pathRenderer->updatePath(animController->pathPoints);

    float lastTime = (float)glfwGetTime();
    float trailTimer = 0.0f;

    std::cout << ">>> 初始模式: 平移+旋转 (Trans+Rot)\n";
    std::cout << ">>> 按 [1] 切换到仅平移模式\n\n";

    while (!glfwWindowShouldClose(window)) {
        float currentTime = (float)glfwGetTime();
        float deltaTime = currentTime - lastTime;
        lastTime = currentTime;

        animController->update(deltaTime);

        // 记录运动轨迹
        if (animController->isPlaying) {
            trailTimer += deltaTime;
            if (trailTimer > 0.02f) {
                trailRenderer->addPosition(animController->currentPosition);
                trailTimer = 0.0f;
            }
        }

        // 更新窗口标题
        char title[512];
        snprintf(title, sizeof(title),
            "Quaternion | Mode: %s | Progress: %.0f%% | Speed: %.1f | %s | [H]Help",
            animController->getModeName(),
            animController->getProgress() * 100.0f,
            animController->animationSpeed,
            animController->useSlerpInterpolation ? "SLERP" : "LERP");
        glfwSetWindowTitle(window, title);

        glClearColor(0.08f, 0.08f, 0.12f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glm::vec3 cameraPos = getCameraPosition();
        glm::mat4 view = glm::lookAt(cameraPos, cameraTarget, glm::vec3(0.0f, 1.0f, 0.0f));
        glm::mat4 projection = glm::perspective(glm::radians(45.0f),
            (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100.0f);

        // 绘制坐标轴
        if (showAxes) {
            simpleShader.use();
            simpleShader.setMat4("model", glm::mat4(1.0f));
            simpleShader.setMat4("view", view);
            simpleShader.setMat4("projection", projection);
            axes.Draw();
        }

        // 绘制路径
        if (showPath) {
            simpleShader.use();
            simpleShader.setMat4("model", glm::mat4(1.0f));
            simpleShader.setMat4("view", view);
            simpleShader.setMat4("projection", projection);
            pathRenderer->Draw();
        }

        // 绘制运动轨迹
        if (showTrail) {
            simpleShader.use();
            simpleShader.setMat4("model", glm::mat4(1.0f));
            simpleShader.setMat4("view", view);
            simpleShader.setMat4("projection", projection);
            trailRenderer->Draw();
        }

        // 设置主着色器
        mainShader.use();
        mainShader.setMat4("view", view);
        mainShader.setMat4("projection", projection);
        mainShader.setVec3("lightPos", glm::vec3(10.0f, 10.0f, 10.0f));
        mainShader.setVec3("viewPos", cameraPos);

        // 绘制起始姿态（绿色线框）
        if (showStartEnd && !animController->pathPoints.empty()) {
            mainShader.setMat4("model", animController->getStartModelMatrix());
            mainShader.setFloat("alpha", 0.7f);
            mainShader.setVec3("overrideColor", glm::vec3(0.2f, 1.0f, 0.3f));
            mainShader.setFloat("useOverrideColor", 1.0f);
            glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
            glLineWidth(2.5f);
            cube.Draw();
            glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        }

        // 绘制终止姿态（红色线框）
        if (showStartEnd && animController->pathPoints.size() > 1) {
            mainShader.setMat4("model", animController->getEndModelMatrix());
            mainShader.setFloat("alpha", 0.7f);
            mainShader.setVec3("overrideColor", glm::vec3(1.0f, 0.3f, 0.2f));
            mainShader.setFloat("useOverrideColor", 1.0f);
            glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
            glLineWidth(2.5f);
            cube.Draw();
            glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        }

        // 绘制当前位置的立方体（实心）
        mainShader.setMat4("model", animController->getModelMatrix());
        mainShader.setFloat("alpha", 1.0f);
        mainShader.setFloat("useOverrideColor", 0.0f);
        cube.Draw();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    delete animController;
    delete pathRenderer;
    delete trailRenderer;
    glfwTerminate();
    return 0;
}

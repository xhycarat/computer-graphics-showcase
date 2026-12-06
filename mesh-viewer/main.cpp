#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

// 添加文本渲染所需的头文件
#include <ft2build.h>
#include FT_FREETYPE_H

#include <filesystem>
#include <iostream>
#include <vector>
#include <string>
#include <map>
#include <cmath>
#include <cfloat>

// ---------------------- Shader utility ----------------------
static void GLCheckError(const char* stmt, const char* fname, int line) {
    GLenum err = glGetError();
    if (err != GL_NO_ERROR) {
        std::cerr << "OpenGL error " << err << ", at " << fname << ":" << line << " - for " << stmt << std::endl;
    }
}
#define GL_CHECK(stmt) do { stmt; GLCheckError(#stmt, __FILE__, __LINE__); } while (0)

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
            char info[1024]; glGetProgramInfoLog(ID, 1024, NULL, info);
            std::cerr << "ERROR::SHADER::PROGRAM:: LINKING_FAILED\n" << info << std::endl;
        }
        glDeleteShader(vs);
        glDeleteShader(fs);
    }
    void use() { glUseProgram(ID); }
    void setMat4(const std::string& name, const glm::mat4& mat) const {
        glUniformMatrix4fv(glGetUniformLocation(ID, name.c_str()), 1, GL_FALSE, glm::value_ptr(mat));
    }
    void setVec2(const std::string& name, const glm::vec2& v) const {
        glUniform2fv(glGetUniformLocation(ID, name.c_str()), 1, glm::value_ptr(v));
    }
    void setVec3(const std::string& name, const glm::vec3& v) const {
        glUniform3fv(glGetUniformLocation(ID, name.c_str()), 1, glm::value_ptr(v));
    }
    void setVec4(const std::string& name, const glm::vec4& v) const {
        glUniform4fv(glGetUniformLocation(ID, name.c_str()), 1, glm::value_ptr(v));
    }
    void setInt(const std::string& name, int v) const {
        glUniform1i(glGetUniformLocation(ID, name.c_str()), v);
    }
    void setFloat(const std::string& name, float v) const {
        glUniform1f(glGetUniformLocation(ID, name.c_str()), v);
    }
private:
    unsigned int compile(unsigned int type, const char* src) {
        unsigned int shader = glCreateShader(type);
        glShaderSource(shader, 1, &src, NULL);
        glCompileShader(shader);
        int success; glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
        if (!success) {
            char info[1024]; glGetShaderInfoLog(shader, 1024, NULL, info);
            std::cerr << "Shader compile error: " << info << std::endl;
        }
        return shader;
    }
};

// ---------------------- 文本渲染器 ----------------------
struct Character {
    unsigned int TextureID;
    glm::ivec2 Size;
    glm::ivec2 Bearing;
    unsigned int Advance;
};

class TextRenderer {
public:
    std::map<char, Character> Characters;
    unsigned int VAO, VBO;
    Shader* textShader;
    bool initialized = false;

    TextRenderer() : textShader(nullptr) {}

    bool init(const std::string& fontPath, unsigned int fontSize = 24) {
        // 文本着色器
        const char* textVS = R"glsl(
            #version 330 core
            layout (location = 0) in vec4 vertex;
            out vec2 TexCoords;
            uniform mat4 projection;
            void main() {
                gl_Position = projection * vec4(vertex. xy, 0.0, 1.0);
                TexCoords = vertex.zw;
            }
        )glsl";

        const char* textFS = R"glsl(
            #version 330 core
            in vec2 TexCoords;
            out vec4 color;
            uniform sampler2D text;
            uniform vec4 textColor;
            void main() {
                float alpha = texture(text, TexCoords).r;
                color = vec4(textColor.rgb, textColor.a * alpha);
            }
        )glsl";

        textShader = new Shader(textVS, textFS);

        FT_Library ft;
        if (FT_Init_FreeType(&ft)) {
            std::cerr << "ERROR::FREETYPE: Could not init FreeType Library" << std::endl;
            return false;
        }

        FT_Face face;
        if (FT_New_Face(ft, fontPath.c_str(), 0, &face)) {
            std::cerr << "ERROR::FREETYPE: Failed to load font:  " << fontPath << std::endl;
            FT_Done_FreeType(ft);
            return false;
        }

        FT_Set_Pixel_Sizes(face, 0, fontSize);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

        // 加载ASCII字符
        for (unsigned char c = 0; c < 128; c++) {
            if (FT_Load_Char(face, c, FT_LOAD_RENDER)) {
                std::cerr << "ERROR::FREETYPE: Failed to load Glyph " << (int)c << std::endl;
                continue;
            }
            unsigned int texture;
            glGenTextures(1, &texture);
            glBindTexture(GL_TEXTURE_2D, texture);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RED,
                face->glyph->bitmap.width,
                face->glyph->bitmap.rows,
                0, GL_RED, GL_UNSIGNED_BYTE,
                face->glyph->bitmap.buffer);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

            Character character = {
                texture,
                glm::ivec2(face->glyph->bitmap.width, face->glyph->bitmap.rows),
                glm::ivec2(face->glyph->bitmap_left, face->glyph->bitmap_top),
                static_cast<unsigned int>(face->glyph->advance.x)
            };
            Characters.insert(std::pair<char, Character>(c, character));
        }

        FT_Done_Face(face);
        FT_Done_FreeType(ft);

        // 配置VAO/VBO
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 6 * 4, NULL, GL_DYNAMIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), 0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindVertexArray(0);

        initialized = true;
        return true;
    }

    void renderText(const std::string& text, float x, float y, float scale, glm::vec4 color, float screenWidth, float screenHeight) {
        if (!initialized || !textShader) return;

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDisable(GL_DEPTH_TEST);

        textShader->use();
        glm::mat4 projection = glm::ortho(0.0f, screenWidth, 0.0f, screenHeight);
        textShader->setMat4("projection", projection);
        textShader->setVec4("textColor", color);

        glActiveTexture(GL_TEXTURE0);
        glBindVertexArray(VAO);

        for (auto c = text.begin(); c != text.end(); c++) {
            if (Characters.find(*c) == Characters.end()) continue;
            Character ch = Characters[*c];

            float xpos = x + ch.Bearing.x * scale;
            float ypos = y - (ch.Size.y - ch.Bearing.y) * scale;
            float w = ch.Size.x * scale;
            float h = ch.Size.y * scale;

            float vertices[6][4] = {
                { xpos,     ypos + h,   0.0f, 0.0f },
                { xpos,     ypos,       0.0f, 1.0f },
                { xpos + w, ypos,       1.0f, 1.0f },
                { xpos,     ypos + h,   0.0f, 0.0f },
                { xpos + w, ypos,       1.0f, 1.0f },
                { xpos + w, ypos + h,   1.0f, 0.0f }
            };

            glBindTexture(GL_TEXTURE_2D, ch.TextureID);
            glBindBuffer(GL_ARRAY_BUFFER, VBO);
            glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
            glBindBuffer(GL_ARRAY_BUFFER, 0);
            glDrawArrays(GL_TRIANGLES, 0, 6);

            x += (ch.Advance >> 6) * scale;
        }

        glBindVertexArray(0);
        glBindTexture(GL_TEXTURE_2D, 0);
        glEnable(GL_DEPTH_TEST);
        glDisable(GL_BLEND);
    }

    ~TextRenderer() {
        if (textShader) delete textShader;
    }
};

// ---------------------- 简化版UI渲染（无需FreeType） ----------------------
class SimpleUI {
public:
    unsigned int VAO, VBO;
    Shader* uiShader;

    SimpleUI() {
        const char* uiVS = R"glsl(
            #version 330 core
            layout (location = 0) in vec2 aPos;
            uniform mat4 projection;
            uniform vec2 offset;
            uniform vec2 size;
            void main() {
                vec2 pos = aPos * size + offset;
                gl_Position = projection * vec4(pos, 0.0, 1.0);
            }
        )glsl";

        const char* uiFS = R"glsl(
            #version 330 core
            out vec4 FragColor;
            uniform vec4 color;
            void main() {
                FragColor = color;
            }
        )glsl";

        uiShader = new Shader(uiVS, uiFS);

        float vertices[] = {
            0.0f, 0.0f,
            1.0f, 0.0f,
            1.0f, 1.0f,
            0.0f, 0.0f,
            1.0f, 1.0f,
            0.0f, 1.0f
        };

        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
        glBindVertexArray(0);
    }

    void drawRect(float x, float y, float width, float height, glm::vec4 color, float screenWidth, float screenHeight) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDisable(GL_DEPTH_TEST);

        uiShader->use();
        glm::mat4 projection = glm::ortho(0.0f, screenWidth, 0.0f, screenHeight);
        uiShader->setMat4("projection", projection);
        uiShader->setVec2("offset", glm::vec2(x, y));
        uiShader->setVec2("size", glm::vec2(width, height));
        uiShader->setVec4("color", color);

        glBindVertexArray(VAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glBindVertexArray(0);

        glEnable(GL_DEPTH_TEST);
        glDisable(GL_BLEND);
    }

    void setVec2(const std::string& name, const glm::vec2& v) {
        glUniform2fv(glGetUniformLocation(uiShader->ID, name.c_str()), 1, glm::value_ptr(v));
    }

    ~SimpleUI() {
        delete uiShader;
    }
};

// ---------------------- 改进的相机系统 ----------------------
class Camera {
public:
    glm::vec3 position = glm::vec3(0.0f, 0.0f, 5.0f);
    glm::vec3 target = glm::vec3(0.0f, 0.0f, 0.0f);
    glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f);
    float distance = 5.0f;
    float yaw = 0.0f;
    float pitch = 20.0f;
    float sensitivity = 0.5f;
    float zoomSpeed = 0.5f;
    float moveSpeed = 0.05f;

    glm::mat4 getViewMatrix() {
        updateCameraPosition();
        return glm::lookAt(position, target, up);
    }

    void processMouseMovement(float xoffset, float yoffset) {
        xoffset *= sensitivity;
        yoffset *= sensitivity;
        yaw += xoffset;
        pitch += yoffset;
        if (pitch > 89.0f) pitch = 89.0f;
        if (pitch < -89.0f) pitch = -89.0f;
        updateCameraPosition();
    }

    void processMouseScroll(float yoffset) {
        distance -= yoffset * zoomSpeed;
        if (distance < 1.0f) distance = 1.0f;
        if (distance > 50.0f) distance = 50.0f;
        updateCameraPosition();
    }

    void processKeyboard(int key) {
        glm::vec3 front = glm::normalize(target - position);
        glm::vec3 right = glm::normalize(glm::cross(front, up));
        switch (key) {
        case GLFW_KEY_W:  position += front * moveSpeed; target += front * moveSpeed; break;
        case GLFW_KEY_S: position -= front * moveSpeed; target -= front * moveSpeed; break;
        case GLFW_KEY_A: position -= right * moveSpeed; target -= right * moveSpeed; break;
        case GLFW_KEY_D: position += right * moveSpeed; target += right * moveSpeed; break;
        case GLFW_KEY_R: reset(); break;
        }
    }

    void reset() {
        position = glm::vec3(0.0f, 0.0f, 5.0f);
        target = glm::vec3(0.0f, 0.0f, 0.0f);
        distance = 5.0f;
        yaw = 0.0f;
        pitch = 20.0f;
    }

private:
    void updateCameraPosition() {
        float pitchRad = glm::radians(pitch);
        float yawRad = glm::radians(yaw);
        position.x = target.x + distance * cos(pitchRad) * sin(yawRad);
        position.y = target.y + distance * sin(pitchRad);
        position.z = target.z + distance * cos(pitchRad) * cos(yawRad);
    }
};

// ---------------------- 模型变换控制器 ----------------------
class ModelTransform {
public:
    glm::vec3 position = glm::vec3(0.0f);
    glm::vec3 rotation = glm::vec3(0.0f);
    glm::vec3 scale = glm::vec3(1.0f);

    void translate(float dx, float dy, float dz) { position += glm::vec3(dx, dy, dz); }
    void rotate(float dx, float dy, float dz) {
        rotation += glm::vec3(dx, dy, dz);
        rotation = glm::mod(rotation, glm::vec3(360.0f));
    }

    void scaleBy(float factor) {
        scale *= factor;
        scale = glm::clamp(scale, glm::vec3(0.1f), glm::vec3(10.0f));
    }

    glm::mat4 getModelMatrix() {
        glm::mat4 model(1.0f);
        model = glm::translate(model, position);
        model = glm::rotate(model, glm::radians(rotation.x), glm::vec3(1, 0, 0));
        model = glm::rotate(model, glm::radians(rotation.y), glm::vec3(0, 1, 0));
        model = glm::rotate(model, glm::radians(rotation.z), glm::vec3(0, 0, 1));
        model = glm::scale(model, scale);
        return model;
    }

    void reset() { position = glm::vec3(0.0f); rotation = glm::vec3(0.0f); scale = glm::vec3(1.0f); }
};

// ---------------------- Mesh / Model loader ----------------------
struct Vertex { glm::vec3 Position, Normal; glm::vec2 TexCoords; };
struct Texture { unsigned int id; std::string type, path; };

unsigned int TextureFromFile(const char* path, const std::string& directory) {
    std::string filename = std::string(path);
    std::string full = directory + "/" + filename;
    int w, h, n;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(full.c_str(), &w, &h, &n, 0);
    if (!data) { std::cerr << "Texture load failed: " << full << "\n"; return 0; }
    GLenum format = n == 1 ? GL_RED : n == 3 ? GL_RGB : GL_RGBA;
    unsigned int id; glGenTextures(1, &id);
    GL_CHECK(glBindTexture(GL_TEXTURE_2D, id));
    GL_CHECK(glTexImage2D(GL_TEXTURE_2D, 0, format, w, h, 0, format, GL_UNSIGNED_BYTE, data));
    GL_CHECK(glGenerateMipmap(GL_TEXTURE_2D));
    GL_CHECK(glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT));
    GL_CHECK(glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT));
    GL_CHECK(glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR));
    GL_CHECK(glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR));
    stbi_image_free(data);
    return id;
}

class Mesh {
public:
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    std::vector<Texture> textures;
    unsigned int VAO;

    Mesh(const std::vector<Vertex>& v, const std::vector<unsigned int>& i, const std::vector<Texture>& t)
        : vertices(v), indices(i), textures(t) {
        setupMesh();
    }

    void Draw(const Shader& shader) {
        unsigned int diffuseNr = 1, specularNr = 1;
        for (unsigned int i = 0; i < textures.size(); i++) {
            glActiveTexture(GL_TEXTURE0 + i);
            std::string name = textures[i].type;
            std::string number = name == "texture_diffuse" ? std::to_string(diffuseNr++) : std::to_string(specularNr++);
            shader.setInt((name + number).c_str(), i);
            glBindTexture(GL_TEXTURE_2D, textures[i].id);
        }
        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, (GLsizei)indices.size(), GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);
        glActiveTexture(GL_TEXTURE0);
    }

private:
    unsigned int VBO, EBO;
    void setupMesh() {
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glGenBuffers(1, &EBO);
        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), &vertices[0], GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), &indices[0], GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Normal));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, TexCoords));
        glBindVertexArray(0);
    }
};

class Model {
public:
    std::vector<Mesh> meshes;
    std::string directory;
    glm::vec3 center = glm::vec3(0.0f);
    float radius = 1.0f;

    Model(const std::string& path) {
        loadModel(path);
        calculateBoundingSphere();
    }

    void Draw(const Shader& shader) {
        for (auto& m : meshes) m.Draw(shader);
    }

    int getTotalTriangles() {
        int t = 0;
        for (auto& m : meshes) t += m.indices.size() / 3;
        return t;
    }

    int getTotalVertices() {
        int v = 0;
        for (auto& m : meshes) v += m.vertices.size();
        return v;
    }

private:
    std::vector<Texture> textures_loaded;

    void loadModel(const std::string& path) {
        Assimp::Importer importer;
        // 优化：添加更多优化标志
        const aiScene* scene = importer.ReadFile(path,
            aiProcess_Triangulate |
            aiProcess_FlipUVs |
            aiProcess_GenNormals |
            aiProcess_OptimizeMeshes |      // 合并小网格
            aiProcess_OptimizeGraph |        // 优化场景图
            aiProcess_JoinIdenticalVertices  // 合并相同顶点
        );
        if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode) {
            std::cerr << "ASSIMP ERROR: " << importer.GetErrorString() << std::endl;
            return;
        }
        directory = path.substr(0, path.find_last_of("/\\"));
        processNode(scene->mRootNode, scene);
    }

    void processNode(aiNode* node, const aiScene* scene) {
        for (unsigned int i = 0; i < node->mNumMeshes; i++) {
            aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];
            meshes.push_back(processMesh(mesh, scene));
        }
        for (unsigned int i = 0; i < node->mNumChildren; i++) {
            processNode(node->mChildren[i], scene);
        }
    }

    Mesh processMesh(aiMesh* mesh, const aiScene* scene) {
        std::vector<Vertex> vertices;
        std::vector<unsigned int> indices;
        std::vector<Texture> textures;

        vertices.reserve(mesh->mNumVertices);
        for (unsigned int i = 0; i < mesh->mNumVertices; i++) {
            Vertex v;
            v.Position = glm::vec3(mesh->mVertices[i].x, mesh->mVertices[i].y, mesh->mVertices[i].z);
            v.Normal = mesh->mNormals ? glm::vec3(mesh->mNormals[i].x, mesh->mNormals[i].y, mesh->mNormals[i].z) : glm::vec3(0, 1, 0);
            v.TexCoords = mesh->mTextureCoords[0] ? glm::vec2(mesh->mTextureCoords[0][i].x, mesh->mTextureCoords[0][i].y) : glm::vec2(0.0f);
            vertices.push_back(v);
        }

        for (unsigned int i = 0; i < mesh->mNumFaces; i++) {
            aiFace face = mesh->mFaces[i];
            for (unsigned int j = 0; j < face.mNumIndices; j++)
                indices.push_back(face.mIndices[j]);
        }

        if (mesh->mMaterialIndex >= 0) {
            aiMaterial* mat = scene->mMaterials[mesh->mMaterialIndex];
            auto diffuseMaps = loadMaterialTextures(mat, aiTextureType_DIFFUSE, "texture_diffuse");
            textures.insert(textures.end(), diffuseMaps.begin(), diffuseMaps.end());
            auto specMaps = loadMaterialTextures(mat, aiTextureType_SPECULAR, "texture_specular");
            textures.insert(textures.end(), specMaps.begin(), specMaps.end());
        }
        return Mesh(vertices, indices, textures);
    }

    std::vector<Texture> loadMaterialTextures(aiMaterial* mat, aiTextureType type, const std::string& typeName) {
        std::vector<Texture> textures;
        for (unsigned int i = 0; i < mat->GetTextureCount(type); i++) {
            aiString str;
            mat->GetTexture(type, i, &str);
            bool skip = false;
            for (unsigned int j = 0; j < textures_loaded.size(); j++) {
                if (std::strcmp(textures_loaded[j].path.data(), str.C_Str()) == 0) {
                    textures.push_back(textures_loaded[j]);
                    skip = true;
                    break;
                }
            }
            if (!skip) {
                Texture tex;
                tex.id = TextureFromFile(str.C_Str(), directory);
                tex.type = typeName;
                tex.path = str.C_Str();
                textures.push_back(tex);
                textures_loaded.push_back(tex);
            }
        }
        return textures;
    }

    void calculateBoundingSphere() {
        glm::vec3 minB(FLT_MAX), maxB(-FLT_MAX);
        for (auto& m : meshes) {
            for (auto& v : m.vertices) {
                minB = glm::min(minB, v.Position);
                maxB = glm::max(maxB, v.Position);
            }
        }
        center = (minB + maxB) * 0.5f;
        radius = 0.0f;
        for (auto& m : meshes) {
            for (auto& v : m.vertices) {
                float dist = glm::length(v.Position - center);
                if (dist > radius) radius = dist;
            }
        }
    }
};

// ---------------------- HUD 帮助提示渲染器（使用简单图形） ----------------------
class HelpOverlay {
public:
    SimpleUI* ui;
    TextRenderer* textRenderer;
    bool showHelp = true;
    bool useTextRendering = false;

    HelpOverlay() {
        ui = new SimpleUI();
        textRenderer = new TextRenderer();
    }

    bool initTextRendering(const std::string& fontPath) {
        if (textRenderer->init(fontPath, 18)) {
            useTextRendering = true;
            return true;
        }
        return false;
    }

    void render(float screenWidth, float screenHeight, int fps, int triangles, const ModelTransform& transform) {
        if (!showHelp) return;

        // 绘制半透明背景
        float panelWidth = 320.0f;
        float panelHeight = 380.0f;
        float panelX = 10.0f;
        float panelY = screenHeight - panelHeight - 10.0f;

        ui->drawRect(panelX, panelY, panelWidth, panelHeight, glm::vec4(0.0f, 0.0f, 0.0f, 0.7f), screenWidth, screenHeight);

        if (useTextRendering) {
            float lineHeight = 22.0f;
            float startY = panelY + panelHeight - 30.0f;
            float textX = panelX + 15.0f;
            glm::vec4 titleColor(1.0f, 0.9f, 0.3f, 1.0f);
            glm::vec4 textColor(1.0f, 1.0f, 1.0f, 1.0f);
            glm::vec4 highlightColor(0.3f, 1.0f, 0.5f, 1.0f);

            textRenderer->renderText("=== 3D Model Viewer ===", textX, startY, 0.9f, titleColor, screenWidth, screenHeight);
            startY -= lineHeight * 1.5f;

            textRenderer->renderText("--- Mouse Controls ---", textX, startY, 0.8f, highlightColor, screenWidth, screenHeight);
            startY -= lineHeight;
            textRenderer->renderText("Left Drag:    Rotate Model", textX, startY, 0.7f, textColor, screenWidth, screenHeight);
            startY -= lineHeight;
            textRenderer->renderText("Right Drag:  Translate Model", textX, startY, 0.7f, textColor, screenWidth, screenHeight);
            startY -= lineHeight;
            textRenderer->renderText("Middle Drag: Scale Model", textX, startY, 0.7f, textColor, screenWidth, screenHeight);
            startY -= lineHeight;
            textRenderer->renderText("Scroll:      Zoom In/Out", textX, startY, 0.7f, textColor, screenWidth, screenHeight);
            startY -= lineHeight * 1.5f;

            textRenderer->renderText("--- Keyboard Controls ---", textX, startY, 0.8f, highlightColor, screenWidth, screenHeight);
            startY -= lineHeight;
            textRenderer->renderText("WASD:        Move Camera", textX, startY, 0.7f, textColor, screenWidth, screenHeight);
            startY -= lineHeight;
            textRenderer->renderText("Arrows:      Move Model XY", textX, startY, 0.7f, textColor, screenWidth, screenHeight);
            startY -= lineHeight;
            textRenderer->renderText("PgUp/PgDn:    Move Model Z", textX, startY, 0.7f, textColor, screenWidth, screenHeight);
            startY -= lineHeight;
            textRenderer->renderText("1/2/3:       Rotate X/Y/Z", textX, startY, 0.7f, textColor, screenWidth, screenHeight);
            startY -= lineHeight;
            textRenderer->renderText("+/-:         Scale Up/Down", textX, startY, 0.7f, textColor, screenWidth, screenHeight);
            startY -= lineHeight;
            textRenderer->renderText("R:           Reset Camera", textX, startY, 0.7f, textColor, screenWidth, screenHeight);
            startY -= lineHeight;
            textRenderer->renderText("Shift+R:     Reset Model", textX, startY, 0.7f, textColor, screenWidth, screenHeight);
            startY -= lineHeight;
            textRenderer->renderText("H:           Toggle Help", textX, startY, 0.7f, textColor, screenWidth, screenHeight);
            startY -= lineHeight * 1.5f;

            // 显示状态信息
            textRenderer->renderText("--- Status ---", textX, startY, 0.8f, highlightColor, screenWidth, screenHeight);
            startY -= lineHeight;

            char buf[128];
            snprintf(buf, sizeof(buf), "FPS: %d  Triangles: %d", fps, triangles);
            textRenderer->renderText(buf, textX, startY, 0.7f, textColor, screenWidth, screenHeight);
            startY -= lineHeight;

            snprintf(buf, sizeof(buf), "Scale: %.2f", transform.scale.x);
            textRenderer->renderText(buf, textX, startY, 0.7f, textColor, screenWidth, screenHeight);
        }
    }

    void toggle() { showHelp = !showHelp; }

    ~HelpOverlay() {
        delete ui;
        delete textRenderer;
    }
};

// ---------------------- Shader source ----------------------
const char* vertexShaderSrc = R"glsl(
#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec2 aTexCoord;
out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoord;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
void main(){
    FragPos = vec3(model * vec4(aPos, 1.0));
    Normal = mat3(transpose(inverse(model))) * aNormal;
    TexCoord = aTexCoord;
    gl_Position = projection * view * vec4(FragPos, 1.0);
}
)glsl";

const char* fragmentShaderSrc = R"glsl(
#version 330 core
in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;
out vec4 FragColor;

struct Light {
    vec3 position;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float intensity;
};

uniform Light light;
uniform vec3 viewPos;
uniform sampler2D texture_diffuse1;
uniform bool useTexture;
uniform float shininess = 32.0;

void main(){
    vec3 norm = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 lightDir = normalize(light.position - FragPos);

    // Ambient
    vec3 ambient = light.ambient * light.intensity;

    // Diffuse
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = light.diffuse * diff * light.intensity;

    // Specular (Blinn-Phong for better performance)
    vec3 halfwayDir = normalize(lightDir + viewDir);
    float spec = pow(max(dot(norm, halfwayDir), 0.0), shininess);
    vec3 specular = light. specular * spec * light.intensity;

    vec3 baseColor = vec3(0.8);
    if(useTexture) {
        baseColor = texture(texture_diffuse1, TexCoord).rgb;
    }

    FragColor = vec4((ambient + diffuse + specular) * baseColor, 1.0);
}
)glsl";

// ---------------------- Globals ----------------------
unsigned int SCR_WIDTH = 1280, SCR_HEIGHT = 800;
Camera camera;
ModelTransform modelTransform;
Model* currentModel = nullptr;
HelpOverlay* helpOverlay = nullptr;
bool leftMousePressed = false, middleMousePressed = false, rightMousePressed = false;
double lastX = 0.0, lastY = 0.0;
float modelRotationSpeed = 0.5f, modelTranslationSpeed = 0.01f, modelScaleSpeed = 0.02f;
int currentFPS = 0;

// ---------------------- Callbacks ----------------------
void framebuffer_size_callback(GLFWwindow* window, int w, int h) {
    glViewport(0, 0, w, h);
    SCR_WIDTH = w;
    SCR_HEIGHT = h;
}

void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        leftMousePressed = action == GLFW_PRESS;
        glfwGetCursorPos(window, &lastX, &lastY);
    }
    if (button == GLFW_MOUSE_BUTTON_RIGHT) {
        rightMousePressed = action == GLFW_PRESS;
        glfwGetCursorPos(window, &lastX, &lastY);
    }
    if (button == GLFW_MOUSE_BUTTON_MIDDLE) {
        middleMousePressed = action == GLFW_PRESS;
        glfwGetCursorPos(window, &lastX, &lastY);
    }
}

void cursor_position_callback(GLFWwindow* window, double xpos, double ypos) {
    if (leftMousePressed) {
        float dx = (float)(xpos - lastX) * modelRotationSpeed;
        float dy = (float)(ypos - lastY) * modelRotationSpeed;
        modelTransform.rotate(dy, dx, 0.0f);
        lastX = xpos;
        lastY = ypos;
    }
    else if (rightMousePressed) {
        float dx = (float)(xpos - lastX) * modelTranslationSpeed;
        float dy = (float)(lastY - ypos) * modelTranslationSpeed;
        modelTransform.translate(dx, dy, 0.0f);
        lastX = xpos;
        lastY = ypos;
    }
    else if (middleMousePressed) {
        float dy = (float)(lastY - ypos);
        float scaleFactor = 1.0f + dy * modelScaleSpeed;
        modelTransform.scaleBy(scaleFactor);
        lastX = xpos;
        lastY = ypos;
    }
}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    float scaleFactor = 1.0f + (float)yoffset * 0.1f;
    modelTransform.scaleBy(scaleFactor);
}

void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (action == GLFW_PRESS || action == GLFW_REPEAT) {
        switch (key) {
        case GLFW_KEY_ESCAPE:
            glfwSetWindowShouldClose(window, true);
            break;
        case GLFW_KEY_H:
            if (helpOverlay) helpOverlay->toggle();
            break;
        case GLFW_KEY_R:
            if (mods & GLFW_MOD_SHIFT) {
                modelTransform.reset();
            }
            else {
                camera.reset();
            }
            break;
        case GLFW_KEY_W:
        case GLFW_KEY_S:
        case GLFW_KEY_A:
        case GLFW_KEY_D:
            camera.processKeyboard(key);
            break;
        case GLFW_KEY_1:
            modelTransform.rotate(10.0f, 0.0f, 0.0f);
            break;
        case GLFW_KEY_2:
            modelTransform.rotate(0.0f, 10.0f, 0.0f);
            break;
        case GLFW_KEY_3:
            modelTransform.rotate(0.0f, 0.0f, 10.0f);
            break;
        case GLFW_KEY_UP:
            modelTransform.translate(0.0f, 0.1f, 0.0f);
            break;
        case GLFW_KEY_DOWN:
            modelTransform.translate(0.0f, -0.1f, 0.0f);
            break;
        case GLFW_KEY_LEFT:
            modelTransform.translate(-0.1f, 0.0f, 0.0f);
            break;
        case GLFW_KEY_RIGHT:
            modelTransform.translate(0.1f, 0.0f, 0.0f);
            break;
        case GLFW_KEY_PAGE_UP:
            modelTransform.translate(0.0f, 0.0f, -0.1f);
            break;
        case GLFW_KEY_PAGE_DOWN:
            modelTransform.translate(0.0f, 0.0f, 0.1f);
            break;
        case GLFW_KEY_KP_ADD:
        case GLFW_KEY_EQUAL:
            modelTransform.scaleBy(1.1f);
            break;
        case GLFW_KEY_KP_SUBTRACT:
        case GLFW_KEY_MINUS:
            modelTransform.scaleBy(0.9f);
            break;
        }
    }
}

// ---------------------- Main ----------------------
int main(int argc, char** argv) {
    const auto assets = std::filesystem::absolute(argv[0]).parent_path() / "assets";
    const std::string modelFile = argc > 1 ? argv[1] : (assets / "viewer-demo.obj").string();

    std::cout << "\n========================================\n";
    std::cout << "      3D Model Viewer - OpenGL\n";
    std::cout << "========================================\n";
    std::cout << "Loading model: " << modelFile << "\n\n";

    if (!glfwInit()) {
        std::cerr << "Failed to init GLFW\n";
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4); // MSAA

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "3D Model Viewer", NULL, NULL);
    if (!window) {
        std::cerr << "Failed to create GLFW window\n";
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    // VSync - 限制帧率以减少CPU/GPU负载
    glfwSwapInterval(1);

    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwSetCursorPosCallback(window, cursor_position_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetKeyCallback(window, key_callback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to init GLAD\n";
        return -1;
    }

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);
    // 背面剔除 - 性能优化
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);

    Shader shader(vertexShaderSrc, fragmentShaderSrc);

    // 加载模型
    try {
        currentModel = new Model(modelFile);
        std::cout << "Model loaded successfully!\n";
        std::cout << "  Meshes: " << currentModel->meshes.size() << "\n";
        std::cout << "  Triangles: " << currentModel->getTotalTriangles() << "\n";
        std::cout << "  Vertices: " << currentModel->getTotalVertices() << "\n\n";
    }
    catch (...) {
        std::cerr << "Failed to load model:  " << modelFile << "\n";
        glfwTerminate();
        return -1;
    }

    // 初始化帮助叠加层
    helpOverlay = new HelpOverlay();

    // 尝试加载字体（Windows常见字体路径）
    std::vector<std::string> fontPaths = {
        "C:/Windows/Fonts/consola.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/segoeui.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/System/Library/Fonts/Helvetica.ttc"
    };

    bool fontLoaded = false;
    for (const auto& path : fontPaths) {
        if (helpOverlay->initTextRendering(path)) {
            std::cout << "Font loaded:  " << path << "\n";
            fontLoaded = true;
            break;
        }
    }

    if (!fontLoaded) {
        std::cout << "Warning: Could not load font.  Help text will be limited.\n";
        std::cout << "Controls will be shown in console only.\n\n";
    }

    std::cout << "Press H to toggle help overlay\n";
    std::cout << "Press ESC to exit\n\n";

    // 设置光照
    shader.use();
    shader.setVec3("light.position", glm::vec3(10.0f, 10.0f, 10.0f));
    shader.setVec3("light.ambient", glm::vec3(0.3f));
    shader.setVec3("light.diffuse", glm::vec3(0.7f));
    shader.setVec3("light.specular", glm::vec3(0.5f));
    shader.setFloat("light.intensity", 1.0f);
    shader.setFloat("shininess", 32.0f);

    // FPS计数器
    double lastTime = glfwGetTime();
    int frameCount = 0;

    // 主渲染循环
    while (!glfwWindowShouldClose(window)) {
        // 计算FPS
        double currentTime = glfwGetTime();
        frameCount++;
        if (currentTime - lastTime >= 1.0) {
            currentFPS = frameCount;
            std::string title = "3D Model Viewer - FPS: " + std::to_string(frameCount) +
                " | Triangles: " + std::to_string(currentModel->getTotalTriangles());
            glfwSetWindowTitle(window, title.c_str());
            frameCount = 0;
            lastTime = currentTime;
        }

        glfwPollEvents();

        // 清除缓冲区
        glClearColor(0.15f, 0.15f, 0.2f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // 渲染模型
        shader.use();
        glm::mat4 projection = glm::perspective(glm::radians(45.0f),
            (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 200.0f);
        glm::mat4 view = camera.getViewMatrix();
        glm::mat4 model = modelTransform.getModelMatrix();

        shader.setMat4("projection", projection);
        shader.setMat4("view", view);
        shader.setMat4("model", model);
        shader.setVec3("viewPos", camera.position);

        bool useTex = false;
        for (auto& m : currentModel->meshes) {
            if (!m.textures.empty()) {
                useTex = true;
                break;
            }
        }
        shader.setInt("useTexture", useTex ? 1 : 0);

        currentModel->Draw(shader);

        // 渲染帮助叠加层
        if (helpOverlay) {
            helpOverlay->render((float)SCR_WIDTH, (float)SCR_HEIGHT, currentFPS,
                currentModel->getTotalTriangles(), modelTransform);
        }

        glfwSwapBuffers(window);
    }

    // 清理
    delete currentModel;
    delete helpOverlay;
    glfwTerminate();

    return 0;
}

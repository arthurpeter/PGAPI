#pragma once

#include "components/simple_scene.h"
#include "components/transform.h"

#include <string>


namespace m2
{
    struct LightInformation {
        glm::vec3 position;
        glm::vec3 color;
		glm::vec3 direction;
        float radius;
    };

    struct Particle {
        glm::vec4 position;
        glm::vec4 speed;
        glm::vec4 color;
    };

    class Tema1 : public gfxc::SimpleScene
    {
    public:
        Tema1();
        ~Tema1();

        void Init() override;

    private:
        void RenderMeshInstanced(Mesh* mesh, Shader* shader, const glm::mat4& modelMatrix, int instances);
        void DrawSegment(Shader* shader, Mesh* mesh, glm::vec3 p1, glm::vec3 p2);
        void DrawProcedural(Shader* shader, const glm::mat4& modelMatrix,
            glm::vec3 p0, glm::vec3 p1, glm::vec3 p2, glm::vec3 p3,
			int type, float limit, int instances, GLuint textureID = 0);
        void RenderTable(Shader* shader, const glm::mat4& modelMatrix);
        void RenderTV(Shader* shader, const glm::mat4& modelMatrix);
		void RenderLamp(Shader* shader, const glm::mat4& modelMatrix);
        void RenderVase(Shader* shader, const glm::mat4& modelMatrix);
        void InitFireworks();
        void RenderFireworks(float deltaTime);
        void CreateFramebuffer(int width, int height);
        void FrameStart() override;
        void Update(float deltaTimeSeconds) override;
        void FrameEnd() override;

        unsigned int UploadCubeMapTexture(const std::string& pos_x, const std::string& pos_y, const std::string& pos_z, const std::string& neg_x, const std::string& neg_y, const std::string& neg_z);

        void OnInputUpdate(float deltaTime, int mods) override;
        void OnKeyPress(int key, int mods) override;
        void OnKeyRelease(int key, int mods) override;
        void OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY) override;
        void OnMouseBtnPress(int mouseX, int mouseY, int button, int mods) override;
        void OnMouseBtnRelease(int mouseX, int mouseY, int button, int mods) override;
        void OnMouseScroll(int mouseX, int mouseY, int offsetX, int offsetY) override;
        void OnWindowResize(int width, int height) override;

    private:
        unsigned int shadowMapFBO;
        unsigned int shadowMapTexture;
        int cubeMapTextureID;
		int tvTextureID;
        float angle;
        unsigned int framebuffer_object;
        unsigned int color_texture;
        unsigned int depth_texture;
        unsigned int type;
        LightInformation lamp;
        float tvRotationAngle;
		float spotCutoff;
		float spotOuterCutoff;
        unsigned int fireworksFBO;
        unsigned int fireworksTexture;
        GLuint particleSSBO;
        unsigned int nrParticles;
        float timeElapsed;
    };
}   // namespace m2

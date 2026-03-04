#include "lab_m2/Tema1/Tema1.h"

#include <vector>
#include <iostream>

#include "stb/stb_image.h"

using namespace std;
using namespace m2;


/*
 *  To find out more about `FrameStart`, `Update`, `FrameEnd`
 *  and the order in which they are called, see `world.cpp`.
 */


Tema1::Tema1()
{
    framebuffer_object = 0;
    color_texture = 0;
    depth_texture = 0;

    angle = 0;

    type = 0;

	tvRotationAngle = 0.0f;

	spotCutoff = 0.9;
	spotOuterCutoff = 0.7;
	timeElapsed = 0.0f;
}


Tema1::~Tema1()
{
}


void Tema1::Init()
{
    auto camera = GetSceneCamera();
    camera->SetPositionAndRotation(glm::vec3(0, -1, 4), glm::quat(glm::vec3(RADIANS(10), 0, 0)));
    camera->Update();

    std::string texturePath = PATH_JOIN(window->props.selfDir, RESOURCE_PATH::TEXTURES, "room");
    std::string tvTexturePath = PATH_JOIN(window->props.selfDir, RESOURCE_PATH::TEXTURES, "tv");
    std::string shaderPath = PATH_JOIN(window->props.selfDir, SOURCE_PATH::M2, "Tema1", "shaders");

    {
        Mesh* mesh = new Mesh("cube");
        mesh->LoadMesh(PATH_JOIN(window->props.selfDir, RESOURCE_PATH::MODELS, "primitives"), "box.obj");
        mesh->UseMaterials(false);
        meshes[mesh->GetMeshID()] = mesh;

    }

    {
        vector<VertexFormat> vertices = {
            VertexFormat(glm::vec3(0,0,0), glm::vec3(0,1,0)),
            VertexFormat(glm::vec3(0,1,0), glm::vec3(0,1,0))
        };
        vector<unsigned int> indices = { 0, 1 };
        Mesh* mesh = new Mesh("dummy_surface");
        mesh->InitFromData(vertices, indices);
        mesh->SetDrawMode(GL_LINES);
        meshes[mesh->GetMeshID()] = mesh;
    }

    {
        Shader* shader = new Shader("ShaderNormal");
        shader->AddShader(PATH_JOIN(shaderPath, "Normal.VS.glsl"), GL_VERTEX_SHADER);
        shader->AddShader(PATH_JOIN(shaderPath, "Normal.FS.glsl"), GL_FRAGMENT_SHADER);
        shader->CreateAndLink();
        shaders[shader->GetName()] = shader;
    }

    {
        Shader* shader = new Shader("CubeMap");
        shader->AddShader(PATH_JOIN(shaderPath, "CubeMap.VS.glsl"), GL_VERTEX_SHADER);
        shader->AddShader(PATH_JOIN(shaderPath, "CubeMap.FS.glsl"), GL_FRAGMENT_SHADER);
        shader->CreateAndLink();
        shaders[shader->GetName()] = shader;
    }

    {
        Shader* shader = new Shader("Framebuffer");
        shader->AddShader(PATH_JOIN(shaderPath, "Framebuffer.VS.glsl"), GL_VERTEX_SHADER);
        shader->AddShader(PATH_JOIN(shaderPath, "Framebuffer.FS.glsl"), GL_FRAGMENT_SHADER);
        shader->AddShader(PATH_JOIN(shaderPath, "Framebuffer.GS.glsl"), GL_GEOMETRY_SHADER);
        shader->CreateAndLink();
        shaders[shader->GetName()] = shader;
    }

    {
        Shader* shader = new Shader("Generation");
        shader->AddShader(PATH_JOIN(shaderPath, "Generation.VS.glsl"), GL_VERTEX_SHADER);
        shader->AddShader(PATH_JOIN(shaderPath, "Generation.GS.glsl"), GL_GEOMETRY_SHADER);
        shader->AddShader(PATH_JOIN(shaderPath, "Generation.FS.glsl"), GL_FRAGMENT_SHADER);
        shader->CreateAndLink();
        shaders[shader->GetName()] = shader;
    }

    {
        Shader* shader = new Shader("ShaderScreen");
        shader->AddShader(PATH_JOIN(shaderPath, "Generation.VS.glsl"), GL_VERTEX_SHADER);
        shader->AddShader(PATH_JOIN(shaderPath, "Generation.GS.glsl"), GL_GEOMETRY_SHADER);
        shader->AddShader(PATH_JOIN(shaderPath, "ScreenTV.FS.glsl"), GL_FRAGMENT_SHADER);
        shader->CreateAndLink();
        shaders[shader->GetName()] = shader;
    }

    {
        Shader* shader = new Shader("ShadowProc");
        shader->AddShader(PATH_JOIN(shaderPath, "Shadow.VS.glsl"), GL_VERTEX_SHADER);
        shader->AddShader(PATH_JOIN(shaderPath, "Shadow.GS.glsl"), GL_GEOMETRY_SHADER);
        shader->AddShader(PATH_JOIN(shaderPath, "Shadow.FS.glsl"), GL_FRAGMENT_SHADER);
        shader->CreateAndLink();
        shaders[shader->GetName()] = shader;
    }

    {
        Shader* shader = new Shader("ShadowNormal");
        shader->AddShader(PATH_JOIN(shaderPath, "ShadowNormal.VS.glsl"), GL_VERTEX_SHADER);
        shader->AddShader(PATH_JOIN(shaderPath, "Shadow.FS.glsl"), GL_FRAGMENT_SHADER);
        shader->CreateAndLink();
        shaders[shader->GetName()] = shader;
    }

    {
        Shader* shader = new Shader("ParticleTV");
        shader->AddShader(PATH_JOIN(shaderPath, "ParticleTV.VS.glsl"), GL_VERTEX_SHADER);
        shader->AddShader(PATH_JOIN(shaderPath, "ParticleTV.GS.glsl"), GL_GEOMETRY_SHADER);
        shader->AddShader(PATH_JOIN(shaderPath, "ParticleTV.FS.glsl"), GL_FRAGMENT_SHADER);
        shader->CreateAndLink();
        shaders[shader->GetName()] = shader;
    }

    InitFireworks();

    cubeMapTextureID = UploadCubeMapTexture(
        PATH_JOIN(texturePath, "pos_x.png"),
        PATH_JOIN(texturePath, "pos_x.png"),
        PATH_JOIN(texturePath, "pos_x.png"),
        PATH_JOIN(texturePath, "pos_x.png"),
        PATH_JOIN(texturePath, "pos_x.png"),
        PATH_JOIN(texturePath, "pos_x.png"));

	tvTextureID = UploadCubeMapTexture(
		PATH_JOIN(tvTexturePath, "pos_x.png"),
		PATH_JOIN(tvTexturePath, "pos_x.png"),
		PATH_JOIN(tvTexturePath, "pos_x.png"),
		PATH_JOIN(tvTexturePath, "pos_x.png"),
		PATH_JOIN(tvTexturePath, "pos_x.png"),
		PATH_JOIN(tvTexturePath, "pos_x.png"));

    {
        TextureManager::LoadTexture(PATH_JOIN(window->props.selfDir, RESOURCE_PATH::TEXTURES), "particle2.png");
        TextureManager::LoadTexture(PATH_JOIN(window->props.selfDir, RESOURCE_PATH::TEXTURES), "wood.png");
        TextureManager::LoadTexture(PATH_JOIN(window->props.selfDir, RESOURCE_PATH::TEXTURES), "vase.png");
    }

    // Create the framebuffer on which the scene is rendered from the perspective of the mesh
    // Texture size must be cubic
    CreateFramebuffer(1024, 1024);

    lamp.position = glm::vec3(0.0f, 2.0f, 0.0f);
    lamp.color = glm::vec3(1.0f, 1.0f, 1.0f);
	lamp.direction = glm::vec3(-1.0f, -2.0f, -1.0f);
    lamp.radius = 15.0f;

    glDisable(GL_CULL_FACE);


    unsigned int shadowWidth = 2048, shadowHeight = 2048;

    glGenFramebuffers(1, &shadowMapFBO);

    glGenTextures(1, &shadowMapTexture);
    glBindTexture(GL_TEXTURE_2D, shadowMapTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, shadowWidth, shadowHeight, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    float borderColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);

    glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, shadowMapTexture, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

}


void Tema1::FrameStart()
{
}

void Tema1::RenderMeshInstanced(Mesh* mesh, Shader* shader, const glm::mat4& modelMatrix, int instances)
{
    if (!mesh || !shader || !shader->GetProgramID())
        return;

    glUseProgram(shader->program);

    glUniformMatrix4fv(glGetUniformLocation(shader->program, "Model"), 1, GL_FALSE, glm::value_ptr(modelMatrix));
    glUniformMatrix4fv(glGetUniformLocation(shader->program, "View"), 1, GL_FALSE, glm::value_ptr(GetSceneCamera()->GetViewMatrix()));
    glUniformMatrix4fv(glGetUniformLocation(shader->program, "Projection"), 1, GL_FALSE, glm::value_ptr(GetSceneCamera()->GetProjectionMatrix()));

    glBindVertexArray(mesh->GetBuffers()->m_VAO);
    glDrawElementsInstanced(mesh->GetDrawMode(), static_cast<int>(mesh->indices.size()), GL_UNSIGNED_INT, (void*)0, instances);
}

void Tema1::DrawSegment(Shader* shader, Mesh* mesh, glm::vec3 p1, glm::vec3 p2)
{
    glm::vec3 dir = p2 - p1;
    float length = glm::length(dir);


    float angle = atan2(dir.z, dir.x);

    glm::mat4 model = glm::mat4(1);
    model = glm::translate(model, p1);
    model = glm::rotate(model, -angle, glm::vec3(0, 1, 0));

    glUniform1f(glGetUniformLocation(shader->program, "max_val"), length);

    RenderMeshInstanced(mesh, shader, model, 40);
}

void Tema1::DrawProcedural(Shader* shader, const glm::mat4& modelMatrix,
    glm::vec3 p0, glm::vec3 p1, glm::vec3 p2, glm::vec3 p3,
	int type, float limit, int instances, GLuint textureID)
{
    if (!shader || !shader->GetProgramID()) return;

    shader->Use();

    glUniform3fv(glGetUniformLocation(shader->program, "control_p0"), 1, glm::value_ptr(p0));
    glUniform3fv(glGetUniformLocation(shader->program, "control_p1"), 1, glm::value_ptr(p1));
    glUniform3fv(glGetUniformLocation(shader->program, "control_p2"), 1, glm::value_ptr(p2));
    glUniform3fv(glGetUniformLocation(shader->program, "control_p3"), 1, glm::value_ptr(p3));

    glUniform1i(glGetUniformLocation(shader->program, "type"), type); // 0=Rot, 1=Trans
    if (type == 0) glUniform1f(glGetUniformLocation(shader->program, "max_rotate"), limit);
    else           glUniform1f(glGetUniformLocation(shader->program, "max_translate"), limit);

    glUniform1i(glGetUniformLocation(shader->program, "no_of_instances"), instances);
    glUniform1i(glGetUniformLocation(shader->program, "no_of_generated_points"), 20); // Rezolutie verticala

    glm::vec3 eyePos = GetSceneCamera()->m_transform->GetWorldPosition();
    glUniform3fv(glGetUniformLocation(shader->program, "eye_position"), 1, glm::value_ptr(eyePos));

    glUniform3fv(glGetUniformLocation(shader->program, "light_direction"), 1, glm::value_ptr(lamp.direction));

    glUniform1f(glGetUniformLocation(shader->program, "spot_cutoff"), spotCutoff);
	glUniform1f(glGetUniformLocation(shader->program, "spot_outer_cutoff"), spotOuterCutoff);

    GLint loc_has_texture = glGetUniformLocation(shader->program, "has_texture");
    GLint loc_u_texture = glGetUniformLocation(shader->program, "u_texture");

    if (textureID > 0)
    {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, textureID);

        glUniform1i(loc_u_texture, 0);
        glUniform1i(loc_has_texture, 1);
    }
    else
    {
        glUniform1i(loc_has_texture, 0);
    }

    glUniformMatrix4fv(glGetUniformLocation(shader->program, "Model"), 1, GL_FALSE, glm::value_ptr(modelMatrix));
    glUniformMatrix4fv(glGetUniformLocation(shader->program, "View"), 1, GL_FALSE, glm::value_ptr(GetSceneCamera()->GetViewMatrix()));
    glUniformMatrix4fv(glGetUniformLocation(shader->program, "Projection"), 1, GL_FALSE, glm::value_ptr(GetSceneCamera()->GetProjectionMatrix()));

    Mesh* mesh = meshes["dummy_surface"];
    glBindVertexArray(mesh->GetBuffers()->m_VAO);
    glDrawElementsInstanced(mesh->GetDrawMode(), static_cast<int>(mesh->indices.size()), GL_UNSIGNED_INT, 0, instances);
}

void Tema1::RenderTable(Shader* shader, const glm::mat4& modelMatrix)
{
    shader->Use();
    glUniform3fv(glGetUniformLocation(shader->program, "light_position"), 1, glm::value_ptr(lamp.position));
    glUniform3fv(glGetUniformLocation(shader->program, "light_color"), 1, glm::value_ptr(lamp.color));
    glUniform1f(glGetUniformLocation(shader->program, "light_radius"), lamp.radius);

    float W = 1.5f, L = 3.0f, H = 0.8f;
    float frameHeight = 0.3f;

    float legH = H - frameHeight;

    glm::vec3 L0(0.04, 0.0, 0.0);
    glm::vec3 L1(0.04, legH * 0.3, 0.05);
    glm::vec3 L2(0.04, legH * 0.6, 0.1);
    glm::vec3 L3(0.04, legH, 0.1);

    glUniform3f(glGetUniformLocation(shader->program, "object_color"), 0.4f, 0.2f, 0.05f);

    float offX = W / 2 - 0.2f, offZ = L / 2 - 0.2f;
    glm::vec3 legs[] = { {offX,0,offZ}, {offX,0,-offZ}, {-offX,0,offZ}, {-offX,0,-offZ} };

    for (int i = 0; i < 4; i++) {
        glm::mat4 mat = glm::translate(modelMatrix, legs[i]);
        DrawProcedural(shader, mat, L0, L1, L2, L3, 0, glm::radians(360.0f), 30, TextureManager::GetTexture("wood.png")->GetTextureID());
    }

    glUniform3f(glGetUniformLocation(shader->program, "object_color"), 0.5f, 0.3f, 0.1f);
    glm::mat4 topCenter = glm::translate(modelMatrix, glm::vec3(0, H, 0));
	float curveAmount = 0.04f;

    // FATA
    {
        glm::vec3 E0(0.0, 0.0, 0.0); glm::vec3 E1(-curveAmount, -frameHeight / 3, curveAmount); glm::vec3 E2(-curveAmount, -frameHeight / 3 * 2, curveAmount); glm::vec3 E3(0.0, -frameHeight, 0.0);
        glm::mat4 mat = glm::translate(topCenter, glm::vec3(-W / 2, 0, L / 2));
        DrawProcedural(shader, mat, E0, E1, E2, E3, 1, W, 40, TextureManager::GetTexture("wood.png")->GetTextureID());
    }
    // SPATE
    {
        glm::vec3 E0(0.0, 0.0, 0.0); glm::vec3 E1(curveAmount, -frameHeight / 3, -curveAmount); glm::vec3 E2(curveAmount, -frameHeight / 3 * 2, -curveAmount); glm::vec3 E3(0.0, -frameHeight, 0.0);
        glm::mat4 mat = glm::translate(topCenter, glm::vec3(W / 2, 0, -L / 2));
        mat = glm::rotate(mat, glm::radians(180.0f), glm::vec3(0, 1, 0));
        DrawProcedural(shader, mat, E0, E1, E2, E3, 1, W, 40, TextureManager::GetTexture("wood.png")->GetTextureID());
    }
    // DREAPTA
    {
        glm::vec3 E0(0.0, 0.0, 0.0); glm::vec3 E1(curveAmount, -frameHeight / 3, curveAmount); glm::vec3 E2(curveAmount, -frameHeight / 3 * 2, curveAmount); glm::vec3 E3(0.0, -frameHeight, 0.0);
        glm::mat4 mat = glm::translate(topCenter, glm::vec3(W / 2, 0, -L / 2));
        mat = glm::rotate(mat, glm::radians(-90.0f), glm::vec3(0, 1, 0));
        DrawProcedural(shader, mat, E0, E1, E2, E3, 1, L, 40, TextureManager::GetTexture("wood.png")->GetTextureID());
    }
    // STANGA
    {
        glm::vec3 E0(0.0, 0.0, 0.0); glm::vec3 E1(-curveAmount, -frameHeight / 3, -curveAmount); glm::vec3 E2(-curveAmount, -frameHeight / 3 * 2, -curveAmount); glm::vec3 E3(0.0, -frameHeight, 0.0);
        glm::mat4 mat = glm::translate(topCenter, glm::vec3(-W / 2, 0, L / 2));
        mat = glm::rotate(mat, glm::radians(90.0f), glm::vec3(0, 1, 0));
        DrawProcedural(shader, mat, E0, E1, E2, E3, 1, L, 40, TextureManager::GetTexture("wood.png")->GetTextureID());
    }

    // CAPAC SUS
    glm::vec3 C0(0, 0, 0), C1(0, 0, 0), C2(0, 0, -1), C3(0, 0, -1);
    {
        glm::mat4 mat = glm::translate(topCenter, glm::vec3(-W / 2, 0, L / 2));
        mat = glm::scale(mat, glm::vec3(1, 1, L));
        DrawProcedural(shader, mat, C0, C1, C2, C3, 1, W, 20, TextureManager::GetTexture("wood.png")->GetTextureID());
    }

    // CAPAC JOS
    {
        glm::mat4 mat = glm::translate(topCenter, glm::vec3(-W / 2, -frameHeight, L / 2));
        mat = glm::scale(mat, glm::vec3(1, 1, L));
        DrawProcedural(shader, mat, C0, C1, C2, C3, 1, W, 20, TextureManager::GetTexture("wood.png")->GetTextureID());
    }
}

void Tema1::RenderTV(Shader* shaderRef, const glm::mat4& modelMatrix)
{
    bool isShadowPass = (strcmp(shaderRef->GetName(), "ShadowProc") == 0);

    Shader* boxShader = isShadowPass ? shaders["ShadowNormal"] : shaders["ShaderNormal"];
    boxShader->Use();

    glm::mat4 lightProjection = glm::perspective(glm::radians(90.0f), 1.0f, 0.1f, 30.0f);
    glm::mat4 lightView = glm::lookAt(lamp.position, lamp.position + lamp.direction, glm::vec3(0, -1, 0));
    glm::mat4 lightSpaceMatrix = lightProjection * lightView;


    if (!isShadowPass) {
        // --- LIGHTING PASS ---
        glUniform3fv(glGetUniformLocation(boxShader->program, "light_position"), 1, glm::value_ptr(lamp.position));
        glUniform3fv(glGetUniformLocation(boxShader->program, "light_color"), 1, glm::value_ptr(lamp.color));
        glUniform1f(glGetUniformLocation(boxShader->program, "light_radius"), lamp.radius);
        glUniform3fv(glGetUniformLocation(boxShader->program, "light_direction"), 1, glm::value_ptr(lamp.direction));
        glUniform1f(glGetUniformLocation(boxShader->program, "spot_cutoff"), spotCutoff);
        glUniform1f(glGetUniformLocation(boxShader->program, "spot_outer_cutoff"), spotOuterCutoff);

        glUniform3f(glGetUniformLocation(boxShader->program, "object_color"), 0.0f, 0.0f, 0.0f);
        glUniform1f(glGetUniformLocation(boxShader->program, "mix_factor"), 0.5f);
        glUniform1i(glGetUniformLocation(boxShader->program, "is_room"), 0);

        glUniformMatrix4fv(glGetUniformLocation(boxShader->program, "lightSpaceMatrix"), 1, GL_FALSE, glm::value_ptr(lightSpaceMatrix));

        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, shadowMapTexture);
        glUniform1i(glGetUniformLocation(boxShader->program, "shadowMap"), 1);

        glUniformMatrix4fv(glGetUniformLocation(boxShader->program, "View"), 1, GL_FALSE, glm::value_ptr(GetSceneCamera()->GetViewMatrix()));
        glUniformMatrix4fv(glGetUniformLocation(boxShader->program, "Projection"), 1, GL_FALSE, glm::value_ptr(GetSceneCamera()->GetProjectionMatrix()));

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_CUBE_MAP, tvTextureID);
        glUniform1i(glGetUniformLocation(boxShader->program, "texture_cubemap"), 0);
    }
    else {
        // --- SHADOW PASS ---
        glUniformMatrix4fv(glGetUniformLocation(boxShader->program, "LightSpaceMatrix"), 1, GL_FALSE, glm::value_ptr(lightSpaceMatrix));
    }

    glm::mat4 boxMat = glm::translate(modelMatrix, glm::vec3(-0.42f, 0, 0));
    boxMat = glm::scale(boxMat, glm::vec3(0.9f, 0.9f, 0.9f));
    glUniformMatrix4fv(glGetUniformLocation(boxShader->program, "Model"), 1, GL_FALSE, glm::value_ptr(boxMat));

    meshes["cube"]->Render();

    Shader* screenShader = isShadowPass ? shaders["ShadowProc"] : shaders["ShaderScreen"];
    screenShader->Use();

    if (isShadowPass) {
        glUniformMatrix4fv(glGetUniformLocation(screenShader->program, "LightSpaceMatrix"), 1, GL_FALSE, glm::value_ptr(lightSpaceMatrix));
    }
    else {
        glUniform3fv(glGetUniformLocation(screenShader->program, "light_position"), 1, glm::value_ptr(lamp.position));
        glUniform3fv(glGetUniformLocation(screenShader->program, "light_color"), 1, glm::value_ptr(lamp.color));
        glUniform1f(glGetUniformLocation(screenShader->program, "light_radius"), lamp.radius);
        glUniform3fv(glGetUniformLocation(screenShader->program, "light_direction"), 1, glm::value_ptr(lamp.direction));
        glUniform1f(glGetUniformLocation(screenShader->program, "spot_cutoff"), spotCutoff);
        glUniform1f(glGetUniformLocation(screenShader->program, "spot_outer_cutoff"), spotOuterCutoff);
        glm::vec3 camPos = GetSceneCamera()->m_transform->GetWorldPosition();
        glUniform3fv(glGetUniformLocation(screenShader->program, "camera_position"), 1, glm::value_ptr(camPos));

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, fireworksTexture);
        glUniform1i(glGetUniformLocation(screenShader->program, "texture_fireworks"), 0);

        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, shadowMapTexture);
        glUniform1i(glGetUniformLocation(screenShader->program, "shadowMap"), 1);

        glUniformMatrix4fv(glGetUniformLocation(screenShader->program, "lightSpaceMatrix"), 1, GL_FALSE, glm::value_ptr(lightSpaceMatrix));
        glUniform3fv(glGetUniformLocation(screenShader->program, "light_position"), 1, glm::value_ptr(lamp.position));

        glUniformMatrix4fv(glGetUniformLocation(screenShader->program, "View"), 1, GL_FALSE, glm::value_ptr(GetSceneCamera()->GetViewMatrix()));
        glUniformMatrix4fv(glGetUniformLocation(screenShader->program, "Projection"), 1, GL_FALSE, glm::value_ptr(GetSceneCamera()->GetProjectionMatrix()));
    }

    float h = 0.8f;
    float curve = 0.1f;
    float edgeR = 0.35f;

    glm::vec3 S0(edgeR, h / 2, 0.0f);
    glm::vec3 S1(edgeR + curve, h / 4, 0.0f);
    glm::vec3 S2(edgeR + curve, -h / 4, 0.0f);
    glm::vec3 S3(edgeR, -h / 2, 0.0f);

    glUniform3f(glGetUniformLocation(screenShader->program, "object_color"), 0.0f, 0.0f, 0.0f);

    glm::mat4 screenMat = modelMatrix;

    screenMat = glm::scale(screenMat, glm::vec3(0.2f, 1.0f, 1.0f));

    screenMat = glm::rotate(screenMat, glm::radians(90.0f), glm::vec3(0, 1, 0));
    screenMat = glm::rotate(screenMat, glm::radians(180.0f), glm::vec3(0, 0, 1));

    DrawProcedural(screenShader, screenMat, S0, S1, S2, S3, 0, glm::radians(180.0f), 40);
}

void Tema1::RenderLamp(Shader* shader, const glm::mat4& modelMatrix)
{
    shader->Use();

    glUniform3fv(glGetUniformLocation(shader->program, "light_position"), 1, glm::value_ptr(lamp.position));
    glUniform3fv(glGetUniformLocation(shader->program, "light_color"), 1, glm::value_ptr(lamp.color));
    glUniform1f(glGetUniformLocation(shader->program, "light_radius"), lamp.radius);
    glUniform3fv(glGetUniformLocation(shader->program, "light_direction"), 1, glm::value_ptr(lamp.direction));
    glUniform1f(glGetUniformLocation(shader->program, "spot_cutoff"), spotCutoff);
    glUniform1f(glGetUniformLocation(shader->program, "spot_outer_cutoff"), spotOuterCutoff);

    glUniform1i(glGetUniformLocation(shader->program, "type"), 0);
    glUniform1f(glGetUniformLocation(shader->program, "max_rotate"), glm::radians(360.0f));
    glUniform1i(glGetUniformLocation(shader->program, "no_of_instances"), 40);
    glUniform1i(glGetUniformLocation(shader->program, "no_of_generated_points"), 20);

    glm::vec3 B0(0.12f, -0.1f, 0.0f);
    glm::vec3 B1(0.12f, 0.05f, 0.0f);
    glm::vec3 B2(0.02f, 0.10f, 0.0f);
    glm::vec3 B3(0.02f, 0.35f, 0.0f);

    glUniform3f(glGetUniformLocation(shader->program, "object_color"), 0.1f, 0.1f, 0.1f);
    DrawProcedural(shader, modelMatrix, B0, B1, B2, B3, 0, glm::radians(360.0f), 40);

    glm::vec3 S0(0.18f, 0.0f, 0.0f);
    glm::vec3 S1(0.15f, 0.15f, 0.0f);
    glm::vec3 S2(0.08f, 0.25f, 0.0f);
    glm::vec3 S3(0.00f, 0.28f, 0.0f);

    glm::mat4 headMat = modelMatrix;
    headMat = glm::translate(headMat, glm::vec3(0.25f, 0.28f, -0.1f));

    headMat = glm::rotate(headMat, glm::radians(70.0f), glm::vec3(0, 0, 1));
    headMat = glm::rotate(headMat, glm::radians(20.0f), glm::vec3(1, 0, 0));

    glUniform3f(glGetUniformLocation(shader->program, "object_color"), 0.9f, 0.85f, 0.6f);
    DrawProcedural(shader, headMat, S0, S1, S2, S3, 0, glm::radians(360.0f), 40);
}

void Tema1::RenderVase(Shader* shader, const glm::mat4& modelMatrix)
{
    shader->Use();

    glUniform3fv(glGetUniformLocation(shader->program, "light_position"), 1, glm::value_ptr(lamp.position));
    glUniform3fv(glGetUniformLocation(shader->program, "light_color"), 1, glm::value_ptr(lamp.color));
    glUniform1f(glGetUniformLocation(shader->program, "light_radius"), lamp.radius);
    glUniform3fv(glGetUniformLocation(shader->program, "light_direction"), 1, glm::value_ptr(lamp.direction));
    glUniform1f(glGetUniformLocation(shader->program, "spot_cutoff"), spotCutoff);
    glUniform1f(glGetUniformLocation(shader->program, "spot_outer_cutoff"), spotOuterCutoff);

    glUniform3f(glGetUniformLocation(shader->program, "object_color"), 0.7f, 0.5f, 0.3f);

    glUniform1i(glGetUniformLocation(shader->program, "type"), 0);
    glUniform1f(glGetUniformLocation(shader->program, "max_rotate"), glm::radians(360.0f));
    glUniform1i(glGetUniformLocation(shader->program, "no_of_instances"), 40);
    glUniform1i(glGetUniformLocation(shader->program, "no_of_generated_points"), 30);

    float height = 0.4f;

    glm::vec3 P0(0.08f, 0.0f, 0.0f);

    glm::vec3 P1(0.25f, height * 0.33f, 0.0f);

    glm::vec3 P2(0.05f, height * 0.75f, 0.0f);

    glm::vec3 P3(0.12f, height, 0.0f);

    DrawProcedural(shader, modelMatrix, P0, P1, P2, P3, 0, glm::radians(360.0f), 40, TextureManager::GetTexture("vase.png")->GetTextureID());
}

void Tema1::InitFireworks()
{
    nrParticles = 2000;

    glGenBuffers(1, &particleSSBO);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, particleSSBO);
    glBufferData(GL_SHADER_STORAGE_BUFFER, nrParticles * sizeof(Particle), NULL, GL_DYNAMIC_DRAW);

    Particle* data = new Particle[nrParticles];
    for (int i = 0; i < nrParticles; i++) {
        data[i].position = glm::vec4(0, -3.0, 0.0, 0);
        data[i].speed = glm::vec4(0, 1.8, 0, -20);
        data[i].color = glm::vec4(1, 1, 1, 1);
    }

    glBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, nrParticles * sizeof(Particle), data);
    delete[] data;
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);

    glGenFramebuffers(1, &fireworksFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, fireworksFBO);

    glGenTextures(1, &fireworksTexture);
    glBindTexture(GL_TEXTURE_2D, fireworksTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 512, 512, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fireworksTexture, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    TextureManager::LoadTexture(PATH_JOIN(window->props.selfDir, RESOURCE_PATH::TEXTURES), "particle2.png");
}

void Tema1::RenderFireworks(float deltaTime)
{
    glBindFramebuffer(GL_FRAMEBUFFER, fireworksFBO);
    glViewport(0, 0, 512, 512);

    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE);

    Shader* shader = shaders["ParticleTV"];
    shader->Use();

    glUniform1f(glGetUniformLocation(shader->program, "time_elapsed"), (float)glfwGetTime());
    glUniform1f(glGetUniformLocation(shader->program, "deltaTime"), deltaTime);

    glm::mat4 view = glm::lookAt(glm::vec3(0, 0, 3), glm::vec3(0, 0, 0), glm::vec3(0, 1, 0));
    glm::mat4 projection = glm::perspective(glm::radians(45.0f), 1.0f, 0.1f, 100.0f);

    glUniformMatrix4fv(glGetUniformLocation(shader->program, "View"), 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(shader->program, "Projection"), 1, GL_FALSE, glm::value_ptr(projection));

    glm::mat4 model = glm::mat4(1);
    glUniformMatrix4fv(glGetUniformLocation(shader->program, "Model"), 1, GL_FALSE, glm::value_ptr(model));

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, TextureManager::GetTexture("particle2.png")->GetTextureID());
    glUniform1i(glGetUniformLocation(shader->program, "sprite_texture"), 0);

    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, particleSSBO);

    glBindVertexArray(meshes["dummy_surface"]->GetBuffers()->m_VAO);
    glDrawArrays(GL_POINTS, 0, nrParticles);

    glDisable(GL_BLEND);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

float Flicker(float time)
{
    float slow = 0.3f * sin(time * 2.0f);

    float fast = 0.15f * sin(time * 17.0f);

    float noise = (static_cast<float>(rand()) / RAND_MAX - 0.5f) * 0.1f;

    float intensity = 1.0f + slow + fast + noise;

    return glm::clamp(intensity, 0.0f, 1.0f);
}

void Tema1::Update(float deltaTimeSeconds)
{
	timeElapsed += deltaTimeSeconds;
	float colorFlicker = Flicker(timeElapsed);
	lamp.color = glm::vec3(colorFlicker);

    RenderFireworks(deltaTimeSeconds);
    angle += 0.5f * deltaTimeSeconds;

    auto camera = GetSceneCamera();

    if (framebuffer_object)
    {
        glBindFramebuffer(GL_FRAMEBUFFER, framebuffer_object);
        glClearColor(0, 0, 0, 1);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glViewport(0, 0, 1024, 1024);

        Shader* shader = shaders["Framebuffer"];
        shader->Use();

        glm::mat4 projection = glm::perspective(glm::radians(90.0f), 1.0f, 0.1f, 100.0f);

        {
            glm::vec3 roomScale = glm::vec3(10.0f, 5.0f, 10.0f);
            glm::vec3 roomPosition = glm::vec3(0.0f, 0.1f, 0.0f);
            glm::mat4 modelMatrix = glm::scale(glm::mat4(1), roomScale);
            modelMatrix = glm::translate(modelMatrix, roomPosition);

            glUniformMatrix4fv(shader->loc_model_matrix, 1, GL_FALSE, glm::value_ptr(modelMatrix));
            glUniformMatrix4fv(shader->loc_view_matrix, 1, GL_FALSE, glm::value_ptr(camera->GetViewMatrix()));
            glUniformMatrix4fv(shader->loc_projection_matrix, 1, GL_FALSE, glm::value_ptr(projection));

            glActiveTexture(GL_TEXTURE1);
            glBindTexture(GL_TEXTURE_CUBE_MAP, cubeMapTextureID);
            glUniform1i(glGetUniformLocation(shader->program, "texture_cubemap"), 1);

            glUniform1i(glGetUniformLocation(shader->program, "cube_draw"), 1);
            glUniform3fv(glGetUniformLocation(shader->program, "light_direction"), 1, glm::value_ptr(lamp.direction));
            glUniform1f(glGetUniformLocation(shader->program, "spot_cutoff"), spotCutoff);
            glUniform1f(glGetUniformLocation(shader->program, "spot_outer_cutoff"), spotOuterCutoff);
            glUniform3f(glGetUniformLocation(shader->program, "object_color"), 0.5f, 0.5f, 0.5f);
            glUniform1f(glGetUniformLocation(shader->program, "mix_factor"), 0.5f);
            glUniform1i(glGetUniformLocation(shader->program, "is_room"), 1);

            meshes["cube"]->Render();
        }

        glBindTexture(GL_TEXTURE_CUBE_MAP, color_texture);
        glGenerateMipmap(GL_TEXTURE_CUBE_MAP);

        //reset drawing to screen
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }

    // Clear the screen
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glViewport(0, 0, window->GetResolution().x, window->GetResolution().y);


    // Draw the cubemap
    {
        Shader* shader = shaders["ShaderNormal"];
        shader->Use();

        glm::vec3 roomScale = glm::vec3(10.0f, 5.0f, 10.0f);

        glm::vec3 roomPosition = glm::vec3(0.0f, 0.1f, 0.0f);
        glm::mat4 modelMatrix = glm::scale(glm::mat4(1), roomScale);
        modelMatrix = glm::translate(modelMatrix, roomPosition);

        glUniformMatrix4fv(shader->loc_model_matrix, 1, GL_FALSE, glm::value_ptr(modelMatrix));
        glUniformMatrix4fv(shader->loc_view_matrix, 1, GL_FALSE, glm::value_ptr(camera->GetViewMatrix()));
        glUniformMatrix4fv(shader->loc_projection_matrix, 1, GL_FALSE, glm::value_ptr(camera->GetProjectionMatrix()));

        int loc_light_pos = shader->GetUniformLocation("light_position");
        glUniform3fv(loc_light_pos, 1, glm::value_ptr(lamp.position));

        int loc_light_color = shader->GetUniformLocation("light_color");
        glUniform3fv(loc_light_color, 1, glm::value_ptr(lamp.color));

        int loc_light_radius = shader->GetUniformLocation("light_radius");
        glUniform1f(loc_light_radius, lamp.radius);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_CUBE_MAP, cubeMapTextureID);
        int loc_texture = shader->GetUniformLocation("texture_cubemap");
        glUniform1i(loc_texture, 0);

        glUniform3fv(glGetUniformLocation(shader->program, "light_direction"), 1, glm::value_ptr(lamp.direction));
        glUniform1f(glGetUniformLocation(shader->program, "spot_cutoff"), spotCutoff);
        glUniform1f(glGetUniformLocation(shader->program, "spot_outer_cutoff"), spotOuterCutoff);
        glUniform3f(glGetUniformLocation(shader->program, "object_color"), 0.5f, 0.5f, 0.5f);
        glUniform1f(glGetUniformLocation(shader->program, "mix_factor"), 0.5f);
        glUniform1i(glGetUniformLocation(shader->program, "is_room"), 1);

        meshes["cube"]->Render();

    }

    glm::mat4 lightProjection = glm::perspective(glm::radians(90.0f), 1.0f, 0.1f, 30.0f);
    glm::mat4 lightView = glm::lookAt(lamp.position, lamp.position + lamp.direction, glm::vec3(0, -1, 0));
    glm::mat4 lightSpaceMatrix = lightProjection * lightView;

    Shader* genShader = shaders["Generation"];
    genShader->Use();

    // Trimitem matricea de umbre
    glUniformMatrix4fv(glGetUniformLocation(genShader->program, "lightSpaceMatrix"), 1, GL_FALSE, glm::value_ptr(lightSpaceMatrix));

    // Trimitem textura de umbre
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, shadowMapTexture);
    glUniform1i(glGetUniformLocation(genShader->program, "shadowMap"), 1);

    // Masa 1 (Left)
    {
        glm::mat4 modelMatrix = glm::mat4(1);
        modelMatrix = glm::translate(modelMatrix, glm::vec3(-2.5f, -2.0f, -1.0f));
        modelMatrix = glm::scale(modelMatrix, glm::vec3(1.5));
        RenderTable(genShader, modelMatrix);
    }

    // Masa 2 (Right)
    {
        glm::mat4 modelMatrix = glm::mat4(1);
        modelMatrix = glm::translate(modelMatrix, glm::vec3(2.5f, -2.0f, 0.5f));
        modelMatrix = glm::rotate(modelMatrix, glm::radians(20.0f), glm::vec3(0, 1, 0));
        modelMatrix = glm::scale(modelMatrix, glm::vec3(1.5));
        RenderTable(genShader, modelMatrix);
    }

	// Televizor
    {
        glm::mat4 modelMatrix = glm::mat4(1);

        modelMatrix = glm::translate(modelMatrix, glm::vec3(-2.5f, -0.35f, -1.0f));
        modelMatrix = glm::rotate(modelMatrix, tvRotationAngle, glm::vec3(0, 1, 0));
    	modelMatrix = glm::translate(modelMatrix, glm::vec3(0.45f, 0.0f, 0.0f));
        RenderTV(genShader, modelMatrix);
    }

	// Lampa
	{
        glm::mat4 modelMatrix = glm::mat4(1);

        glm::vec3 lampPos = glm::vec3(2.5f, -0.6f, 0.5f);
        modelMatrix = glm::translate(modelMatrix, lampPos);
		modelMatrix = glm::scale(modelMatrix, glm::vec3(2.0f));

        modelMatrix = glm::rotate(modelMatrix, glm::radians(135.0f), glm::vec3(0, 1, 0));
        RenderLamp(genShader, modelMatrix);

        
        glm::vec3 bulbPos = lampPos + glm::vec3(0.0f, 0.65f, -0.0f);

        lamp.position = bulbPos;

   
        glm::vec3 target = glm::vec3(-2.5f, -1.0f, -1.3f);

        lamp.direction = glm::normalize(target - bulbPos);
	}


    // Vaza 1 (Stânga TV-ului / Z+)
    {
        glm::mat4 modelMatrix = glm::mat4(1);
        modelMatrix = glm::translate(modelMatrix, glm::vec3(-2.4f, -0.8f, -2.5f));
        modelMatrix = glm::scale(modelMatrix, glm::vec3(2.0f));
        RenderVase(genShader, modelMatrix);
    }

    // Vaza 2 (Dreapta TV-ului / Z-)
    {
        glm::mat4 modelMatrix = glm::mat4(1);
        modelMatrix = glm::translate(modelMatrix, glm::vec3(-2.4f, -0.8f, 1.0f));
		modelMatrix = glm::scale(modelMatrix, glm::vec3(2.0f));
        RenderVase(genShader, modelMatrix);
    }

    glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
    glViewport(0, 0, 2048, 2048);
    glClear(GL_DEPTH_BUFFER_BIT);

    // A. OBIECTE STANDARD
    {
        Shader* sDefault = shaders["ShadowNormal"];
        sDefault->Use();
        glUniformMatrix4fv(glGetUniformLocation(sDefault->program, "LightSpaceMatrix"), 1, GL_FALSE, glm::value_ptr(lightSpaceMatrix));

        // Randare Pereți
        glm::mat4 modelMatrix = glm::scale(glm::mat4(1), glm::vec3(10.0f, 5.0f, 10.0f));
        modelMatrix = glm::translate(modelMatrix, glm::vec3(0.0f, 0.0f, 0.0f));
        glUniformMatrix4fv(glGetUniformLocation(sDefault->program, "Model"), 1, GL_FALSE, glm::value_ptr(modelMatrix));

        meshes["cube"]->Render();
    }

    // B. OBIECTE PROCEDURALE
    {
        Shader* sProc = shaders["ShadowProc"];
        sProc->Use();
        glUniformMatrix4fv(glGetUniformLocation(sProc->program, "LightSpaceMatrix"), 1, GL_FALSE, glm::value_ptr(lightSpaceMatrix));

        // Masa 1
        glm::mat4 modelMatrix = glm::translate(glm::mat4(1), glm::vec3(-2.5f, -2.0f, -1.0f));
        modelMatrix = glm::scale(modelMatrix, glm::vec3(1.5));
        RenderTable(sProc, modelMatrix);

        // Masa 2
        modelMatrix = glm::translate(glm::mat4(1), glm::vec3(2.5f, -2.0f, 0.5f));
        modelMatrix = glm::rotate(modelMatrix, glm::radians(20.0f), glm::vec3(0, 1, 0));
        modelMatrix = glm::scale(modelMatrix, glm::vec3(1.5));
        RenderTable(sProc, modelMatrix);

        // Televizor
        modelMatrix = glm::translate(glm::mat4(1), glm::vec3(-2.5f, -0.35f, -1.0f));
        modelMatrix = glm::rotate(modelMatrix, tvRotationAngle, glm::vec3(0, 1, 0));
        modelMatrix = glm::translate(modelMatrix, glm::vec3(0.45f, 0.0f, 0.0f));
        RenderTV(sProc, modelMatrix);

        // Vaza 1
		modelMatrix = glm::translate(glm::mat4(1), glm::vec3(-2.4f, -0.8f, -2.5f));
		modelMatrix = glm::scale(modelMatrix, glm::vec3(2.0f));
		RenderVase(sProc, modelMatrix);

		// Vaza 2
		modelMatrix = glm::translate(glm::mat4(1), glm::vec3(-2.4f, -0.8f, 1.0f));
		modelMatrix = glm::scale(modelMatrix, glm::vec3(2.0f));
		RenderVase(sProc, modelMatrix);
		
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);


}


void Tema1::FrameEnd()
{
    // DrawCoordinateSystem();
}


unsigned int Tema1::UploadCubeMapTexture(const std::string& pos_x, const std::string& pos_y, const std::string& pos_z, const std::string& neg_x, const std::string& neg_y, const std::string& neg_z)
{
    int width, height, chn;

    unsigned char* data_pos_x = stbi_load(pos_x.c_str(), &width, &height, &chn, 0);
    unsigned char* data_pos_y = stbi_load(pos_y.c_str(), &width, &height, &chn, 0);
    unsigned char* data_pos_z = stbi_load(pos_z.c_str(), &width, &height, &chn, 0);
    unsigned char* data_neg_x = stbi_load(neg_x.c_str(), &width, &height, &chn, 0);
    unsigned char* data_neg_y = stbi_load(neg_y.c_str(), &width, &height, &chn, 0);
    unsigned char* data_neg_z = stbi_load(neg_z.c_str(), &width, &height, &chn, 0);

    unsigned int textureID = 0;
    glGenTextures(1, &textureID);

    glBindTexture(GL_TEXTURE_CUBE_MAP, textureID);


    glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);

    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    if (GLEW_EXT_texture_filter_anisotropic) {
        float maxAnisotropy;

        glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &maxAnisotropy);
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, maxAnisotropy);
    }

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data_pos_x);
    glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_Y, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data_pos_y);
    glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_Z, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data_pos_z);
    glTexImage2D(GL_TEXTURE_CUBE_MAP_NEGATIVE_X, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data_neg_x);
    glTexImage2D(GL_TEXTURE_CUBE_MAP_NEGATIVE_Y, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data_neg_y);
    glTexImage2D(GL_TEXTURE_CUBE_MAP_NEGATIVE_Z, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data_neg_z);

    glGenerateMipmap(GL_TEXTURE_CUBE_MAP);
    if (GetOpenGLError() == GL_INVALID_OPERATION)
    {
        cout << "\t[NOTE] : For students : DON'T PANIC! This error should go away when completing the tasks." << std::endl;
    }

    // Free memory
    SAFE_FREE(data_pos_x);
    SAFE_FREE(data_pos_y);
    SAFE_FREE(data_pos_z);
    SAFE_FREE(data_neg_x);
    SAFE_FREE(data_neg_y);
    SAFE_FREE(data_neg_z);

    return textureID;
}

void Tema1::CreateFramebuffer(int width, int height)
{
    glGenFramebuffers(1, &framebuffer_object);
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer_object);

    glGenTextures(1, &color_texture);
    glBindTexture(GL_TEXTURE_CUBE_MAP, color_texture);

    for (unsigned int i = 0; i < 6; ++i) {
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);
    }

    if (color_texture) {
        //cubemap params
        glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);

        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        if (GLEW_EXT_texture_filter_anisotropic) {
            float maxAnisotropy;

            glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &maxAnisotropy);
            glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, maxAnisotropy);
        }
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

        // Bind the color textures to the framebuffer as a color attachments
        glFramebufferTexture(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, color_texture, 0);

        glGenerateMipmap(GL_TEXTURE_CUBE_MAP);

        std::vector<GLenum> draw_textures;
        draw_textures.push_back(GL_COLOR_ATTACHMENT0);
        glDrawBuffers(draw_textures.size(), &draw_textures[0]);

    }

    glGenTextures(1, &depth_texture);
    glBindTexture(GL_TEXTURE_CUBE_MAP, depth_texture);


    for (unsigned int i = 0; i < 6; ++i) {
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_DEPTH_COMPONENT24, width, height, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    }

    if (depth_texture) {
        glFramebufferTexture(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, depth_texture, 0);
    }

    glCheckFramebufferStatus(GL_FRAMEBUFFER);

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}


void Tema1::OnInputUpdate(float deltaTime, int mods)
{
    // Treat continuous update based on input

    float speed = 2.0f;

    if (window->KeyHold(GLFW_KEY_1)) {
        tvRotationAngle += speed * deltaTime;
    }
    if (window->KeyHold(GLFW_KEY_2)) {
        tvRotationAngle -= speed * deltaTime;
    }
}


void Tema1::OnKeyPress(int key, int mods)
{
    // Add key press event
    if (key == GLFW_KEY_1)
    {
        type = 1;
    }

    if (key == GLFW_KEY_2)
    {
        type = 0;
    }
}


void Tema1::OnKeyRelease(int key, int mods)
{
    // Add key release event
}


void Tema1::OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY)
{
    // Add mouse move event
}


void Tema1::OnMouseBtnPress(int mouseX, int mouseY, int button, int mods)
{
    // Add mouse button press event
}


void Tema1::OnMouseBtnRelease(int mouseX, int mouseY, int button, int mods)
{
    // Add mouse button release event
}


void Tema1::OnMouseScroll(int mouseX, int mouseY, int offsetX, int offsetY)
{
    // Treat mouse scroll event
}


void Tema1::OnWindowResize(int width, int height)
{
    // Treat window resize event
}

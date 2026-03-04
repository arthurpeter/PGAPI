#include "lab_m2/Tema2/Tema2.h"
#include <vector>
#include <iostream>
#include "pfd/portable-file-dialogs.h"

using namespace std;
using namespace m2;

Tema2::Tema2()
{
    outputMode = 0;
    gpuProcessing = false;
    saveScreenToImage = false;
    window->SetSize(600, 600);

    focusPosition = glm::vec2(300, 300);
    focusRadius = 150.0f;
    frameBuffer = nullptr;
}

Tema2::~Tema2()
{
    if (frameBuffer) delete frameBuffer;
}

void Tema2::Init()
{
    // Incarcam imaginea
    originalImage = TextureManager::LoadTexture(PATH_JOIN(window->props.selfDir, RESOURCE_PATH::TEXTURES, "cube", "pos_x.png"), nullptr, "image", true, true);
    processedImage = TextureManager::LoadTexture(PATH_JOIN(window->props.selfDir, RESOURCE_PATH::TEXTURES, "cube", "pos_x.png"), nullptr, "newImage", true, true);

    // Quad
    {
        Mesh* mesh = new Mesh("quad");
        mesh->LoadMesh(PATH_JOIN(window->props.selfDir, RESOURCE_PATH::MODELS, "primitives"), "quad.obj");
        mesh->UseMaterials(false);
        meshes[mesh->GetMeshID()] = mesh;
    }

    // Shader
    std::string shaderPath = PATH_JOIN(window->props.selfDir, SOURCE_PATH::M2, "Tema2", "shaders");
    {
        Shader* shader = new Shader("BokehShader");
        shader->AddShader(PATH_JOIN(shaderPath, "VertexShader.glsl"), GL_VERTEX_SHADER);
        shader->AddShader(PATH_JOIN(shaderPath, "FragmentShader.glsl"), GL_FRAGMENT_SHADER);
        shader->CreateAndLink();
        shaders[shader->GetName()] = shader;
    }

    // Framebuffer MRT (2 texturi)
    glm::ivec2 resolution = window->GetResolution();
    frameBuffer = new FrameBuffer();
    frameBuffer->Generate(resolution.x, resolution.y, 2);
}

void Tema2::ApplyFilter(Shader* shader, Texture2D* tex1, Texture2D* tex2, int mode, int flip, glm::vec2 blurDir)
{
    shader->Use();

    glm::ivec2 res = window->GetResolution();
    glUniform2i(shader->GetUniformLocation("screenSize"), res.x, res.y);
    glUniform1i(shader->GetUniformLocation("outputMode"), mode);
    glUniform1i(shader->GetUniformLocation("flipVertical"), flip);
    glUniform2f(shader->GetUniformLocation("u_focusNode"), focusPosition.x, res.y - focusPosition.y);
    glUniform1f(shader->GetUniformLocation("u_focusRadius"), focusRadius);

    glUniform2f(shader->GetUniformLocation("u_blurDir"), blurDir.x, blurDir.y);

    glUniform1i(shader->GetUniformLocation("textureImage"), 0);
    tex1->BindToTextureUnit(GL_TEXTURE0);

    if (tex2) {
        glUniform1i(shader->GetUniformLocation("textureExtra"), 1);
        tex2->BindToTextureUnit(GL_TEXTURE1);
    }

    RenderMesh(meshes["quad"], shader, glm::mat4(1));
}

void Tema2::FrameStart()
{
}

void Tema2::Update(float deltaTimeSeconds)
{
    ClearScreen();

    if (window->MouseHold(GLFW_MOUSE_BUTTON_LEFT)) {
        if (!mousePressed) {
            if (outputMode == 0) outputMode = 4;
            else outputMode = 0;
            mousePressed = true;
        }
    }
    else { mousePressed = false; }

    auto shader = shaders["BokehShader"];
    Texture2D* sourceTex = (gpuProcessing) ? originalImage : processedImage;

    glm::vec2 dirHoriz = glm::vec2(1.0f, 0.0f);
    glm::vec2 dirVert = glm::vec2(0.0f, 1.0f);

    if (outputMode == 3 || outputMode == 4)
    {
        frameBuffer->Bind();

        ApplyFilter(shader, sourceTex, nullptr, 1, 1, dirHoriz);

        FrameBuffer::BindDefault();

        Texture2D* blurTex = frameBuffer->GetTexture(0);
        Texture2D* dataTex = frameBuffer->GetTexture(1);


        ApplyFilter(shader, blurTex, dataTex, 2, 0, dirVert);

        if (outputMode == 4) {
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glDisable(GL_DEPTH_TEST);
            ApplyFilter(shader, sourceTex, nullptr, 3, 1, glm::vec2(0));
            glEnable(GL_DEPTH_TEST);
            glDisable(GL_BLEND);
        }
    }
    else
    {
        if (outputMode == 1) {
            ApplyFilter(shader, sourceTex, nullptr, 1, 1, dirHoriz);
        }
        else if (outputMode == 2) {
            ApplyFilter(shader, sourceTex, nullptr, 1, 1, dirVert);
        }
        else {
            ApplyFilter(shader, sourceTex, nullptr, 0, 1, glm::vec2(0));
        }
    }

    if (saveScreenToImage) {
        saveScreenToImage = false;
        GLenum format = (originalImage->GetNrChannels() == 4) ? GL_RGBA : GL_RGB;
        glReadPixels(0, 0, originalImage->GetWidth(), originalImage->GetHeight(), format, GL_UNSIGNED_BYTE, processedImage->GetImageData());
        processedImage->UploadNewData(processedImage->GetImageData());
        SaveImage("output_" + std::to_string(outputMode));
        float ar = (float)originalImage->GetWidth() / originalImage->GetHeight();
        window->SetSize((int)(600 * ar), 600);
    }
}


void Tema2::FrameEnd()
{
    DrawCoordinateSystem();
}

void Tema2::OnFileSelected(const std::string& fileName)
{
    if (fileName.size())
    {
        std::cout << fileName << endl;
        originalImage = TextureManager::LoadTexture(fileName, nullptr, "image", true, true);
        processedImage = TextureManager::LoadTexture(fileName, nullptr, "newImage", true, true);

        float aspectRatio = static_cast<float>(originalImage->GetWidth()) / originalImage->GetHeight();
        window->SetSize(static_cast<int>(600 * aspectRatio), 600);
    }
}

void Tema2::SaveImage(const std::string& fileName)
{
    cout << "Saving image! ";
    processedImage->SaveToFile((fileName + ".png").c_str());
    cout << "[Done]" << endl;
}

void Tema2::OpenDialog()
{
    std::vector<std::string> filters = { "Image Files", "*.png *.jpg *.jpeg *.bmp", "All Files", "*" };
    auto selection = pfd::open_file("Select a file", ".", filters).result();
    if (!selection.empty()) OnFileSelected(selection[0]);
}

void Tema2::OnInputUpdate(float deltaTime, int mods)
{
}

void Tema2::OnKeyPress(int key, int mods)
{
    if (key == GLFW_KEY_F || key == GLFW_KEY_SPACE) OpenDialog();

    if (key >= GLFW_KEY_0 && key <= GLFW_KEY_4)
    {
        outputMode = key - GLFW_KEY_0;
        cout << "Output Mode: " << outputMode << endl;
    }

    if (key == GLFW_KEY_EQUAL || key == GLFW_KEY_KP_ADD)
    {
        focusRadius += 10.0f;
        cout << "Focus Radius: " << focusRadius << endl;
    }
    if (key == GLFW_KEY_MINUS || key == GLFW_KEY_KP_SUBTRACT)
    {
        focusRadius -= 10.0f;
        if (focusRadius < 0) focusRadius = 0;
        cout << "Focus Radius: " << focusRadius << endl;
    }

    if (key == GLFW_KEY_S && mods & GLFW_MOD_CONTROL)
    {
        saveScreenToImage = true;
    }
}

void Tema2::OnKeyRelease(int key, int mods) {}

void Tema2::OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY) {
	focusPosition = glm::vec2(mouseX, mouseY);
}

void Tema2::OnMouseBtnPress(int mouseX, int mouseY, int button, int mods)
{
}

void Tema2::OnMouseBtnRelease(int mouseX, int mouseY, int button, int mods) {}
void Tema2::OnMouseScroll(int mouseX, int mouseY, int offsetX, int offsetY) {}
void Tema2::OnWindowResize(int width, int height)
{
    if (frameBuffer) {
        delete frameBuffer;
        frameBuffer = new FrameBuffer();
        frameBuffer->Generate(width, height, 2);
    }
}
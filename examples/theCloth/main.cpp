#include <iostream>

#include <raylib.h>
#include <raymath.h> //Needed for most Raylib math functions
#include <cyclone/cyclone.h>
#include <imgui.h>
#include <rlImGui.h>
#include <vector>
#include <cstring>
#include <memory>

#include <ew/camera.h>

#include <cyclone/cloth.h>
#include <cyclone/RigidBody.h>

#include "rlgl.h"
#include "cyclone/SphereCollider.h"
#include "ew/conversions.h"


enum Scene
{
    Default = 0,
    ClothTearing,
    BoxCollision,
    SphereCollision
};

struct AppSettings
{
    float spinSpeed = 2.0f; //Radians per second
    Vector3 position; //Position of the cube
    Vector2 mousePosition;

    int currentLayout = 3;
    Color cubeColor = RED;
    std::vector<cyclone::Vector3> pointList;

    cyclone::Vector3 clothOrigin = {-10, 10, 0};

    int clothWidth = 20;
    int clothHeight = 20;
    float clothSpacing = 1.0f;
    float pointMass = 1.0f;

    bool showParticles = true;
    bool cutMode = false;
    bool doTearing = false;

    Vector3 cubeDimensions = {10.0f, 10.0f, 10.0f};

    float sphereRadius = 5.0f;
    int sphereRings = 32;
    int sphereSlices = 32;

    Scene currentScene = ClothTearing;

    //wind settings
    bool windOn = false;
    float windDirection[3] = {0.0f, 0.0f, 1.0f};
    float windSpeed = 10.0f;
    float windStrength = 0.5f;
    float windGust = 0.5f;

} _appSettings;

struct SceneData
{
    std::unique_ptr<cyclone::Cloth> cloth;
    std::unique_ptr<cyclone::RigidBody> rigidBody;
    std::unique_ptr<cyclone::Collider> collider;

    Model colliderModel = {0};
    bool hasColliderModel = false;

    std::vector<cyclone::VerletParticle*> anchorParticles;

};

struct Interaction
{
    bool isDragging = false;
    float dragDistance = 0.0f;
    cyclone::VerletParticle *hitParticle = nullptr;
};

// Helper function that creates the transform matrix for drawing the stick cylinder mesh to be used when raycasting
// Need to pass in the two positions for the start and end of teh cylinder (kind of like DrawModelCylinderEX)
// Cant put it in the stick class because then Stick.h will need to know about raylib which starts to cause some spaghetti
Matrix GetStickTransform(Vector3 particleOnePos, Vector3 particleTwoPos)
{
    // Since we need to subtract the vector positions from each other to get the vector between them,
    // this makes particleOnePos the lower point so the stick doesn't point downward,
    // need to do this because QuaternionFromVector3ToVector3 can't rotate (0, 1, 0) into (0, -1, 0),
    // because the function can't pick which way to flip dowanward so we just keep it always pointing in the positive y direction
    // in drawing this is fine because a cylinder draw from eitehr starting point looks the same
    if (particleTwoPos.y < particleOnePos.y)
    {
        Vector3 tmp = particleOnePos;
        particleOnePos = particleTwoPos;
        particleTwoPos = tmp;
    }

    Vector3 diff = Vector3Subtract(particleTwoPos, particleOnePos);
    // Gets the vector difference between both points (the direction and teh length)
    float length = Vector3Length(diff);
    // Getting the magnitude (length) of the difference vector to figure out the distance between the two points


    Vector3 dir = Vector3Scale(diff, 1.0f / length);
    // Normalizes the vector to get the direction the cylinder should draw in (dividing by length normalizes)
    Quaternion q = QuaternionFromVector3ToVector3({0, 1, 0}, dir);
    // Rotates from (0, 1, 0) to the stick's direction and stores that rotation in a quaternion so the stick is rotated correctly

    // Combines the previous steps into one matrix.
    // Matrix Scale stretches the cylinder only along the y so it's now length tall. x and z stay the same so the radius of the cylinder doesn't change
    // Quaternion to Matrix turns the stored rotation of the stick into a matrix for matrix math and makes the stick rotate correctly
    // Matrix Translate makes the stick start at the 'particleOnPos' (could have been switched to particle two's position if it's y was lower),
    // also since we already have the direction and length the stick needs to go in we don't need to directly set the end point because the rest already handles it stopping at the right position
    return MatrixScale(1.0f, length, 1.0f) * QuaternionToMatrix(q) * MatrixTranslate(
               particleOnePos.x, particleOnePos.y, particleOnePos.z);
}

static void LoadScene(SceneData &data, Scene scene, Interaction &input)
{
    input = Interaction{};

    //reset all to null on new scene
    data.cloth.reset();
    data.collider.reset();
    data.rigidBody.reset();
    data.anchorParticles.clear();

    if (data.hasColliderModel)
    {
        UnloadModel(data.colliderModel);
        data.hasColliderModel = false;
    }

    _appSettings.currentScene = scene;

    bool horizontal = (scene == BoxCollision || scene == SphereCollision);

    data.cloth = std::make_unique<cyclone::Cloth>(_appSettings.clothWidth, _appSettings.clothHeight,
                                                  _appSettings.clothSpacing, _appSettings.clothOrigin,
                                                  _appSettings.pointMass, horizontal);

    for (auto particle: data.cloth->getParticles())
    {
        if (particle->getIsAnchor())
        {
            data.anchorParticles.push_back(particle);
        }
    }

    if (scene == BoxCollision || scene == SphereCollision)
    {
        data.rigidBody = std::make_unique<cyclone::RigidBody>(cyclone::Vector3(0, 0, 10), cyclone::Vector3(0, 0, 0),
                                                              cyclone::Vector3(0, 0, 0), 1, 1, 0);
        data.rigidBody.get()->calculateDerivedData();

        if (scene == BoxCollision)
        {
            data.collider = std::make_unique<cyclone::BoxCollider>(cyclone::Vector3(_appSettings.cubeDimensions.x / 2, _appSettings.cubeDimensions.y / 2, _appSettings.cubeDimensions.z / 2));
            data.colliderModel = LoadModelFromMesh(GenMeshCube(_appSettings.cubeDimensions.x, _appSettings.cubeDimensions.y, _appSettings.cubeDimensions.z));
        } else
        {
            data.collider = std::make_unique<cyclone::SphereCollider>(_appSettings.sphereRadius);
            data.colliderModel = LoadModelFromMesh(GenMeshSphere(_appSettings.sphereRadius, _appSettings.sphereRings, _appSettings.sphereSlices));
        }

        data.hasColliderModel = true;

        data.collider->setBody(data.rigidBody.get());
        data.collider->updateInternals();
        data.cloth->addCollider(data.collider.get());

    }
}

int main()
{
    // Initialization
    //--------------------------------------------------------------------------------------
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(1280, 720, "Cloth Simulation");


    rlImGuiSetup(true);
    Camera3D camera = {0};
    camera.position = {0.0f, 10.0f, 15.0f}; // Camera position
    camera.target = {0.0f, 0.0f, 0.0f}; // Camera looking at point
    camera.up = {0.0f, 1.0f, 0.0f}; // Camera up vecto
    camera.fovy = 45.0f; // Camera vertical field-of-view in degrees
    camera.projection = CAMERA_PERSPECTIVE; // Camera projection type - perspective vs orthographic

    // Function Introduction
    void SetupLayout(int layout);

    // For a fixed update
    float fixedTimeStep = 0.01f;
    float accumulator = 0;

    // Used for 'particle cutting'
    float mouseRadius = 20.0f;

    SceneData sceneData;
    Interaction input;

    LoadScene(sceneData, _appSettings.currentScene, input);

    //this gets set by the ImGui buttons
    int requestedScene = -1;

    while (!WindowShouldClose())
    {

        cyclone::Cloth &theCloth = *sceneData.cloth;

        //Seconds between previous frame and this one
        float deltaTime = GetFrameTime();
        accumulator += deltaTime;

        //Input
        if (IsMouseButtonPressed(MOUSE_RIGHT_BUTTON))
        {
            DisableCursor();
        }
        if (IsMouseButtonReleased(MOUSE_RIGHT_BUTTON))
        {
            EnableCursor();
        }
        //Only allow movement if the cursor is hidden
        if (IsCursorHidden())
        {
            ew::UpdateFlyCamera(&camera, deltaTime);
        }
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT))
        {
            // For cutting the Cloth
            Ray ray = GetScreenToWorldRay(GetMousePosition(), camera);

            Vector2 mouse = GetMousePosition();


            if (!input.isDragging)
            {
                //for dragging
                for (auto *particle: theCloth.getAnchorParticles())
                {
                    RayCollision anchorDrag = GetRayCollisionSphere(ray, ew::CTR(particle->getCurrentPosition()), 3);

                    if (anchorDrag.hit)
                    {
                        input.hitParticle = particle;
                        input.isDragging = true;
                        input.dragDistance = Vector3Distance(camera.position,
                                                             ew::CTR(input.hitParticle->getCurrentPosition()));
                    }
                }
            }

            if (input.isDragging && input.hitParticle != nullptr)
            {
                Vector3 targetPos = ray.position + ray.direction * input.dragDistance;

                input.hitParticle->setCurrentPosition(ew::RTC(targetPos));
                input.hitParticle->setPreviousPosition(ew::RTC(targetPos));
            }

            if (_appSettings.doTearing && !input.isDragging)
            {
                // For Cutting and Tearing
                for (auto *stick: theCloth.getSticks())
                {
                    if (!stick->getIsActive()) continue;

                    Vector2 a = GetWorldToScreen(ew::CTR(stick->getParticleOne()->getCurrentPosition()), camera);
                    Vector2 b = GetWorldToScreen(ew::CTR(stick->getParticleTwo()->getCurrentPosition()), camera);

                    if (Vector2Distance(a, mouse) < mouseRadius || Vector2Distance(b, mouse) < mouseRadius)
                    {
                        stick->Break();
                        continue;
                    }
                }
            }
        }

        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
        {
            input.isDragging = false;
            input.hitParticle = nullptr;
        }

        while (accumulator > fixedTimeStep)
        {
            if (_appSettings.windOn)
            {
                cyclone::Vector3 direction(_appSettings.windDirection[0], _appSettings.windDirection[1], _appSettings.windDirection[2]);
                if (direction.magnitude() > 0.0001)
                    direction.normalise();

                float time = (float)GetTime();
                float gust = 1.0f + _appSettings.windGust * sinf(time * 1.7f) * sinf(time * 0.6f);

                theCloth.applyWind(direction * (_appSettings.windSpeed * gust), _appSettings.windStrength, fixedTimeStep);
            }

            theCloth.integrate(fixedTimeStep);
            accumulator -= fixedTimeStep;
        }

        if (_appSettings.doTearing)
        {
            for (auto *stick: theCloth.getSticks())
            {
                if (!stick->getIsActive()) continue;

                if (stick->getDistance() > stick->getLength() * 1.2f)
                {
                    stick->Break();
                }
            }
        }

        BeginDrawing();

        BeginMode3D(camera);
        ClearBackground(SKYBLUE);

        if (sceneData.hasColliderModel && sceneData.rigidBody)
        {
            Vector3 colliderPosition = ew::CTR(sceneData.rigidBody->getPosition());
            DrawModel(sceneData.colliderModel, colliderPosition, 1.0f, WHITE);
            DrawModelWires(sceneData.colliderModel, colliderPosition, 1.0f, BLACK);
        }

        rlDisableBackfaceCulling();

        for (int y = 0; y < _appSettings.clothHeight - 1; y++)
        {
            for (int x = 0; x < _appSettings.clothWidth - 1; x++)
            {
                cyclone::VerletParticle* a = theCloth.getParticles().at(x + y * _appSettings.clothWidth);
                cyclone::VerletParticle* b = theCloth.getParticles().at((x + 1) + y * _appSettings.clothWidth);
                cyclone::VerletParticle* c = theCloth.getParticles().at(x + (y + 1) * _appSettings.clothWidth);
                cyclone::VerletParticle* d = theCloth.getParticles().at((x + 1) + (y + 1) * _appSettings.clothWidth);

                if (a->getStick1()->getIsActive() && a->getStick2()->getIsActive()
                    && b->getStick2()->getIsActive() && c->getStick1()->getIsActive())
                {
                    Vector3 topLeft = ew::CTR(a->getCurrentPosition());
                    Vector3 topRight = ew::CTR(b->getCurrentPosition());
                    Vector3 bottomLeft = ew::CTR(c->getCurrentPosition());
                    Vector3 bottomRight = ew::CTR(d->getCurrentPosition());

                    DrawTriangle3D(topLeft, bottomLeft, topRight, BLUE); // counter-clockwise = front face
                    DrawTriangle3D(topRight, bottomLeft, bottomRight, BLUE);
                }
            }
        }

        for (auto stick: theCloth.getSticks())
        {
            if (stick->getIsActive())
            {
                DrawLine3D(ew::CTR(stick->getParticleOne()->getCurrentPosition()), ew::CTR(stick->getParticleTwo()->getCurrentPosition()), BLACK);
            }
        }

        // Draw the particles only when true
        if (_appSettings.showParticles)
        {
            for (auto* particle : theCloth.getParticles())
            {
                DrawSphereEx(ew::CTR(particle->getCurrentPosition()), 0.1, 3, 3, RED);
            }
        }

        EndMode3D();

        DrawFPS(GetScreenWidth() - 128, 16);

        rlImGuiBegin();

        ImGui::Begin("SETTINGS");

        const char *sceneNames[] = {"Default", "Cloth Tearing", "Box Collision", "Sphere Collision"};

        ImGui::Text("Scene: %s", sceneNames[_appSettings.currentScene]);

        static const char* currentSelection = sceneNames[0];
        if (ImGui::BeginCombo("##combo", sceneNames[_appSettings.currentScene]))
        {
            for (int n = 0; n < IM_ARRAYSIZE(sceneNames); n++)
            {
                bool selectionMade = (currentSelection == sceneNames[n]);
                if (ImGui::Selectable(sceneNames[n], selectionMade))
                {
                    currentSelection = sceneNames[n];
                    requestedScene = n;
                }
        }
            ImGui::EndCombo();
        }

        ImGui::Separator();

        ImGui::Text("General Settings");

        if (ImGui::Button("Spawn Scene"))
            requestedScene = _appSettings.currentScene;

        ImGui::SameLine();

        if (ImGui::Button("Reset Settings"))
        {
            _appSettings.clothWidth = 20;
            _appSettings.clothHeight = 20;
            _appSettings.clothSpacing = 1.0f;
            _appSettings.pointMass = 1.0f;
            _appSettings.showParticles = true;
            _appSettings.cutMode = false;
            _appSettings.windOn = false;
            _appSettings.doTearing = false;
            _appSettings.cubeDimensions = {10,10,10};
            _appSettings.sphereRadius = 5.0f;
            _appSettings.sphereRings = 32;
            _appSettings.sphereSlices = 32;
             _appSettings.windDirection[0] = 0.0f;
             _appSettings.windDirection[1] = 0.0f;
             _appSettings.windDirection[2] = 1.0f;
            _appSettings.windSpeed = 10.0f;
            _appSettings.windStrength = 0.5f;
            _appSettings.windGust = 0.5f;

            requestedScene = _appSettings.currentScene;
        }

        if (ImGui::Button("Unpin All Anchors"))
            theCloth.particlesPinned(false);

        ImGui::Checkbox("Show Particles", &_appSettings.showParticles);

        ImGui::Checkbox("Allow Cutting", &_appSettings.cutMode);

        ImGui::Checkbox("Allow Tearing", &_appSettings.doTearing);

        ImGui::PushItemWidth(100);

        if (ImGui::DragInt("Cloth Width", &_appSettings.clothWidth, 1.0f, 1.0f, 30))
            requestedScene = _appSettings.currentScene;

        if (ImGui::DragInt("Cloth Height ", &_appSettings.clothHeight, 1.0f, 1.0f, 30))
            requestedScene = _appSettings.currentScene;

        if (ImGui::DragFloat("Cloth Spacing", &_appSettings.clothSpacing, 0.01f))
            requestedScene = _appSettings.currentScene;

        if (ImGui::DragFloat("point Mass", &_appSettings.pointMass, 0.01f, 0.1f, 100.0f))
            requestedScene = _appSettings.currentScene;

        ImGui::PopItemWidth();

        if (_appSettings.currentScene == BoxCollision || _appSettings.currentScene == SphereCollision)
        {
            ImGui::Separator();

            ImGui::Text("Scene Specific Settings");

            if (_appSettings.currentScene == BoxCollision )
            {
                if (ImGui::DragFloat3("Cube Dimensions", &_appSettings.cubeDimensions.x, 1.0f, 1.0f, 100.0f))
                    requestedScene = _appSettings.currentScene;

            }
            else if (_appSettings.currentScene == SphereCollision)
            {
                if (ImGui::DragFloat("Sphere Radius", &_appSettings.sphereRadius, 0.10, 0.10, 100.0f))
                    requestedScene = _appSettings.currentScene;

                if (ImGui::DragInt("Sphere Rings", &_appSettings.sphereRings, 1, 3, 64))
                    requestedScene = _appSettings.currentScene;

                if (ImGui::DragInt("Sphere Slices", &_appSettings.sphereSlices, 1, 3, 64))
                    requestedScene = _appSettings.currentScene;

            }
        }

        ImGui::Separator();

        ImGui::Text("Active Anchor Particles");

        for (int i = 0; i < sceneData.anchorParticles.size(); ++i)
        {
            ImGui::PushID(i);
            ImGui::Text("Anchor %d", i + 1);
            ImGui::DragFloat3("##" , &sceneData.anchorParticles.at(i)->m_position.x, 0.01f);
            ImGui::PopID();
        }


        ImGui::Separator();
        ImGui::Checkbox("Wind", &_appSettings.windOn);
        ImGui::DragFloat3("Wind Direction", _appSettings.windDirection, 0.05f, -1.0f, 1.0f);
        ImGui::SliderFloat("Wind Speed", &_appSettings.windSpeed, 0.00f, 40.0f);
        ImGui::SliderFloat("Wind Strength", &_appSettings.windStrength, 0.0f, 10.0f);
        ImGui::SliderFloat("Gustiness", &_appSettings.windGust, 0.0f, 1.0f);

        ImGui::End();

        rlImGuiEnd();

        EndDrawing();

        // Apply a scene change now that nothing is using the old scene
        if (requestedScene >= 0)
        {
            LoadScene(sceneData, static_cast<Scene>(requestedScene), input);
            accumulator = 0;
            requestedScene = -1;
        }
    }

    // Cleanup
    sceneData.cloth.reset();
    sceneData.collider.reset();
    sceneData.rigidBody.reset();
    if (sceneData.hasColliderModel) UnloadModel(sceneData.colliderModel);

    rlImGuiShutdown();
    CloseWindow();
}

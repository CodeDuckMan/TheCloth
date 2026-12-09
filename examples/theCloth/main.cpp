#include <iostream>

#include <raylib.h>
#include <raymath.h> //Needed for most Raylib math functions
#include <cyclone/cyclone.h>
#include <imgui.h>
#include <rlImGui.h>
#include <vector>
#include <cstring>

#include <ew/camera.h>

#include <cyclone/cloth.h>
#include <cyclone/RigidBody.h>

#include "rlgl.h"
#include "cyclone/SphereCollider.h"
#include "ew/conversions.h"

struct AppSettings {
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

}_appSettings;

enum class Layouts {
    TopAnchored = 0,
    OneAnchor,
    TwoAnchors,
    FourAnchors,
    COUNT // Helper to track total items
};

int main() {
    // Initialization
   //--------------------------------------------------------------------------------------
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(1280, 720, "Hello World");


    rlImGuiSetup(true);
    Camera3D camera = { 0 };
    camera.position = {0.0f, 10.0f, 15.0f };   // Camera position
    camera.target = { 0.0f, 0.0f, 0.0f };       // Camera looking at point
    camera.up = { 0.0f, 1.0f, 0.0f };           // Camera up vecto
    camera.fovy = 45.0f;                        // Camera vertical field-of-view in degrees
    camera.projection = CAMERA_PERSPECTIVE;     // Camera projection type - perspective vs orthographic

    // Function Introduction
    void SetupLayout(int layout);

    const char* layoutNames[] = { "TopAnchored", "OneAnchor", "TwoAnchors", "FourAnchors" };
    static_assert(IM_ARRAYSIZE(layoutNames) == static_cast<int>(Layouts::COUNT), "Array size mismatch");

    // Cube Stuff
    cyclone::Vector3 cubePosition(0.0f, 0.0f, 0.0f);
    float cubeYaw = 0.0f;
    Model cubeModel = LoadModelFromMesh(GenMeshCube(5, 5, 5));

    cyclone::RigidBody boxBody(cyclone::Vector3(0.0f, 0.0f, 10.0f), cyclone::Vector3(0.0f, 0.0f, 0.0f), cyclone::Vector3(0.0f, 0.0f, 0.0f), 1, 1, 0);
    boxBody.calculateDerivedData();

    cyclone::RigidBody sphereBody(cyclone::Vector3(0, 0, 10), cyclone::Vector3(0.0f, 0.0f, 0.0f), cyclone::Vector3(0.0f, 0.0f, 0.0f), 1, 1, 0);
    sphereBody.calculateDerivedData();

    cyclone::BoxCollider boxCollider(cyclone::Vector3(5, 5, 5));

    cyclone::SphereCollider sphereCollider(2.5);

    boxCollider.setBody(&boxBody);
    boxCollider.updateInternals();

    sphereCollider.setBody(&sphereBody);
    sphereCollider.updateInternals();

    Model rigidBodyModel = LoadModelFromMesh(GenMeshCube(10, 10, 10));

    Model sphereModel = LoadModelFromMesh(GenMeshSphere(2.5, 16, 16));

    boxBody.setPosition(cyclone::Vector3(0,0,10));

    cyclone::Vector3 bp = boxBody.getPosition();
    cyclone::Vector3 ca = boxCollider.getAxis(3);
    printf("body pos: %f %f %f\n", bp.x, bp.y, bp.z);
    printf("collider: %f %f %f\n", ca.x, ca.y, ca.z);
    // Point Stuff
    SetupLayout(0);
    bool particlesAnchored = true;

    // For a fixed update
    float fixedTimeStep = 0.01f;
    float accumulator = 0;

    // THE CLOTH
    cyclone::Cloth theCloth = cyclone::Cloth(_appSettings.clothWidth, _appSettings.clothHeight, _appSettings.clothSpacing, _appSettings.clothOrigin, _appSettings.pointMass, true);

    theCloth.addCollider(&sphereCollider);
    boxBody.calculateDerivedData();
    float hitParticleInverseMass;
    bool isDragging = false;
    cyclone::VerletParticle* hitParticle = nullptr;
    // For raycasting things
    while (!WindowShouldClose()) {
        //Seconds between previous frame and this one
        float deltaTime = GetFrameTime();
        accumulator += deltaTime;

        //Input
        if (IsMouseButtonPressed(MOUSE_RIGHT_BUTTON)) {
            DisableCursor();
        }
        if (IsMouseButtonReleased(MOUSE_RIGHT_BUTTON)) {
            EnableCursor();
        }
        //Only allow movement if the cursor is hidden
        if (IsCursorHidden()) {
            ew::UpdateFlyCamera(&camera, deltaTime);
        }
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT))
        {
            // For cutting the Cloth
            Ray ray = GetScreenToWorldRay(GetMousePosition(), camera);

            for (int i = 0; i < theCloth.getParticles().size(); i++)
            {


                cyclone::VerletParticle* p = theCloth.getParticles()[i];
                RayCollision rayCollision = GetRayCollisionSphere(ray, ew::CTR(p->getCurrentPosition()), 1);


                /*if (rayCollision.hit)
                {
                    p.get
                }*/

                cyclone::Stick* s = theCloth.getSticks()[i];



                //RayCollision rayCollision = GetRayCollisionSphere(ray, ew::CTR(s->getCenterPosition()), 1);

                // need to check if mouse ray is between particle 1 and 2

                //std::cout << s->getCenterPosition().x << ", " << s->getCenterPosition().y << ", " << s->getCenterPosition().z << "\n";

                /*if (rayCollision.hit)
                {
                    s->Break();
                }*/

                //GetRaycol
            }


            // For dragging particles
            /*Ray ray = GetScreenToWorldRay(GetMousePosition(), camera);
            for (int i = 0; i < theCloth.getParticles().size(); i++)
            {
                cyclone::VerletParticle* p = theCloth.getParticles()[i];
                RayCollision rayCollision = GetRayCollisionSphere(ray, ew::CTR(p->getCurrentPosition()), 1);

                if (rayCollision.hit)
                {
                    isDragging = true;
                    hitParticle = p;

                    Vector3 startDragPoint = rayCollision.point;

                    hitParticleInverseMass = hitParticle->getInverseMass();

                    Vector3 currentDragPoint = rayCollision.point;
                    float dragDistance = Vector3Distance(startDragPoint, currentDragPoint);

                    p->setInverseMass(0);
                    p->setCurrentPosition(ew::RTC(ray.position + ray.direction * dragDistance));
                    p->setPreviousPosition(ew::RTC(ray.position + ray.direction * dragDistance));
                }

            }*/
        }
        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
        {
            // For dragging particles
            //if (hitParticle != nullptr) hitParticle->setInverseMass(hitParticleInverseMass);
        }


        // Integrating the Cloth
        while (accumulator > fixedTimeStep)
        {
            theCloth.integrate(fixedTimeStep);
            accumulator -= fixedTimeStep;
        }


        //Spin the cube
        cubeYaw += _appSettings.spinSpeed * deltaTime;

        //Model.transform allows us to modify the model (local->world) matrix directly
        //Concatenation order is left to right
        //Note that Raylib does come with optional operator overloads for C++!
        cubeModel.transform = MatrixRotateY(cubeYaw) * MatrixTranslate(cubePosition.x, cubePosition.y, cubePosition.z);

        //Drawing
        BeginDrawing();

        //3D mode draws objects in right-handed vector space
        BeginMode3D(camera);
        ClearBackground(SKYBLUE);

        DrawModel(sphereModel, ew::CTR(sphereCollider.getAxis(3)), 1.0f, WHITE);
        DrawModelWires(sphereModel, ew::CTR(sphereCollider.getAxis(3)), 1.0f, BLACK);

        //DrawModel(rigidBodyModel, ew::CTR(boxCollider.getAxis(3)), 1.0f, WHITE);
        //DrawModelWires(rigidBodyModel, ew::CTR(boxCollider.getAxis(3)), 1.0f, BLACK);

        // Drawing the Points

        int numPoints = theCloth.getParticles().size();

        for (int i = 0; i < numPoints; i++)
        {
            //DrawSphere(ew::CTR(theCloth.getParticles()[i]->getCurrentPosition()), 0.5, RED);
        }


        // Drawing the Polygons
        rlDisableBackfaceCulling();
        for (int y = 0; y < _appSettings.clothHeight - 1; y++) {
            for (int x = 0; x < _appSettings.clothWidth - 1 ; x++) {
                cyclone::Vector3 a = theCloth.getParticles().at(x + y * _appSettings.clothWidth)->getCurrentPosition();
                cyclone::Vector3 b = theCloth.getParticles().at((x + 1) + y * _appSettings.clothWidth)->getCurrentPosition();
                cyclone::Vector3 c = theCloth.getParticles().at(x + (y + 1) * _appSettings.clothWidth)->getCurrentPosition();
                cyclone::Vector3 d = theCloth.getParticles().at((x + 1) + (y + 1) * _appSettings.clothWidth)->getCurrentPosition();
                Vector3 topLeft = ew::CTR(a);
                Vector3 topRight = ew::CTR(b);
                Vector3 bottomLeft = ew::CTR(c);
                Vector3 bottomRight = ew::CTR(d);
                DrawTriangle3D(topLeft, bottomLeft, topRight, BLUE);   // counter-clockwise = front face
                DrawTriangle3D(topRight, bottomLeft, bottomRight, BLUE);
            }
        }
        rlEnableBackfaceCulling();


        // Drawing the Sticks
        for (cyclone::Stick* s : theCloth.getSticks()) {
            DrawLine3D(ew::CTR(s->getParticleOne()->getCurrentPosition()),
                       ew::CTR(s->getParticleTwo()->getCurrentPosition()), WHITE);
        }
        switch (_appSettings.currentLayout)
        {
            default: // This is top anchor
                for (int i = 0; i < _appSettings.currentLayout + 1; i++)
                {
                    DrawModel(cubeModel, {static_cast<float>(i) * 5, 0, 0}, 1.0f, _appSettings.cubeColor);
                    DrawModelWires(cubeModel, { static_cast<float>(i) * 5,0,0 }, 1.0f, BLACK);

                }
                for (auto point: _appSettings.pointList)
                {
                    DrawModel(sphereModel, { ew::CTR(point)}, 1.0f, _appSettings.cubeColor);
                    DrawModelWires(sphereModel, { ew::CTR(point)}, 1.0f, BLACK);
                }

                break;

            case static_cast<int>(Layouts::OneAnchor):
                for (int i = 0; i < _appSettings.currentLayout + 1; i++)
                {
                    DrawModel(cubeModel, {static_cast<float>(i) * 5, 0, 0}, 1.0f, _appSettings.cubeColor);
                    DrawModelWires(cubeModel, { static_cast<float>(i) * 5,0,0 }, 1.0f, BLACK);
                }
                for (auto point: _appSettings.pointList)
                {
                    DrawModel(sphereModel, { ew::CTR(point)}, 1.0f, _appSettings.cubeColor);
                    DrawModelWires(sphereModel, { ew::CTR(point)}, 1.0f, BLACK);
                }

                break;

            case static_cast<int>(Layouts::TwoAnchors):
                for (int i = 0; i < _appSettings.currentLayout + 1; i++)
                {
                    DrawModel(cubeModel, {static_cast<float>(i) * 5, 0, 0}, 1.0f, _appSettings.cubeColor);
                    DrawModelWires(cubeModel, { static_cast<float>(i) * 5,0,0 }, 1.0f, BLACK);
                }
                for (auto point: _appSettings.pointList)
                {
                    DrawModel(sphereModel, { ew::CTR(point)}, 1.0f, _appSettings.cubeColor);
                    DrawModelWires(sphereModel, { ew::CTR(point)}, 1.0f, BLACK);
                }

                break;

            case static_cast<int>(Layouts::FourAnchors):
                for (int i = 0; i < _appSettings.currentLayout + 1; i++)
                {
                    DrawModel(cubeModel, {static_cast<float>(i) * 5, 0, 0}, 1.0f, _appSettings.cubeColor);
                    DrawModelWires(cubeModel, { static_cast<float>(i) * 5,0,0 }, 1.0f, BLACK);
                }
                for (auto point: _appSettings.pointList)
                {
                    //DrawModel(sphereModel, { ew::CTR(point)}, 1.0f, _appSettings.cubeColor);
                    //DrawModelWires(sphereModel, { ew::CTR(point)}, 1.0f, BLACK);
                }

                break;
        }

        EndMode3D();

        //Outside of 3D mode, we can draw 2D things directly to the screen in pixel coordinates
        DrawCircle(32, 32, 16.f, BLUE);
        DrawText("RayLib Text!", 64, 16, 32, WHITE);
        DrawFPS(GetScreenWidth() - 128, 16);

        //ImGUI
        //All ImGui calls must be between rlGuiBegin() and rlImGuiEnd()
        rlImGuiBegin();
        ImGui::Begin("SETTINGS");
        ImGui::DragFloat("SpinSpeed", &_appSettings.spinSpeed);

        ImGui::Text("Room Layout");

        if (ImGui::Combo(" ", &_appSettings.currentLayout, layoutNames, IM_ARRAYSIZE(layoutNames)))
        {
            SetupLayout((int)_appSettings.currentLayout);
        }

        if (ImGui::Button("Un Pin Corners", ImVec2(32.0f, 32.0f)))
            theCloth.particlesPinned(!particlesAnchored);

        ImGui::End();

        // ImGui::ShowDemoWindow(&open);

        rlImGuiEnd();

        EndDrawing();
    }
    UnloadModel(cubeModel);
    CloseWindow();
}

void SetupLayout(int layout)
{
    switch (layout)
    {
        default: // This is top anchor
            _appSettings.cubeColor = RED;
            _appSettings.pointList.clear();

            for (int i = 0; i < layout + 1; i++)
            {
                float angle = (2.0f * PI * static_cast<float>(i)) / static_cast<float>(layout) + 1.0f;
                _appSettings.pointList.emplace_back( cosf(angle), sinf(angle) + 5, 0 );
            }
            break;

        case 1:
            _appSettings.cubeColor = BLUE;
            _appSettings.pointList.clear();

            for (int i = 0; i < layout + 1; i++)
            {
                float angle = (2.0f * PI * i) / layout + 1;
                _appSettings.pointList.emplace_back( cosf(angle), sinf(angle) + 5, 0 );
            }
            break;

        case 2:
            _appSettings.cubeColor = GREEN;
            _appSettings.pointList.clear();

            for (int i = 0; i < layout + 1; i++)
            {
                float angle = (2.0f * PI * i) / layout + 1;
                _appSettings.pointList.emplace_back( cosf(angle), sinf(angle) + 5, 0 );
            }
            break;

        case 3:
            _appSettings.cubeColor = YELLOW;
            _appSettings.pointList.clear();

            for (int i = 0; i < layout + 1; i++)
            {
                float angle = (2.0f * PI * i) / layout + 1;
                _appSettings.pointList.emplace_back( cosf(angle), sinf(angle) + 5, 0 );
            }
            break;
    }
}
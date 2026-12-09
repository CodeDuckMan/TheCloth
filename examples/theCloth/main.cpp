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

    Vector3 diff = Vector3Subtract(particleTwoPos, particleOnePos); // Gets the vector difference between both points (the direction and teh length)
    float length = Vector3Length(diff); // Getting the magnitude (length) of the difference vector to figure out the distance between the two points
    

    Vector3 dir = Vector3Scale(diff, 1.0f / length); // Normalizes the vector to get the direction the cylinder should draw in (dividing by length normalizes)
    Quaternion q = QuaternionFromVector3ToVector3({ 0, 1, 0 }, dir); // Rotates from (0, 1, 0) to the stick's direction and stores that rotation in a quaternion so the stick is rotated correctly

    // Combines the previous steps into one matrix.
    // Matrix Scale stretches the cylinder only along the y so it's now length tall. x and z stay the same so the radius of the cylinder doesn't change
    // Quaternion to Matrix turns the stored rotation of the stick into a matrix for matrix math and makes the stick rotate correctly
    // Matrix Translate makes the stick start at the 'particleOnPos' (could have been switched to particle two's position if it's y was lower),
    // also since we already have the direction and length the stick needs to go in we don't need to directly set the end point because the rest already handles it stopping at the right position
    return MatrixScale(1.0f, length, 1.0f) * QuaternionToMatrix(q) * MatrixTranslate(particleOnePos.x, particleOnePos.y, particleOnePos.z);
}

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
    // For raycasting things

    // For drawing the sticks
    Mesh stickMesh = GenMeshCylinder(0.1f, 1, 5);
    Model stickModel = LoadModelFromMesh(stickMesh);
    Material stickMaterial = LoadMaterialDefault();

    // Used for 'particle cutting'
    float mouseRadius = 20.0f;

    // For dragging the anchor points
    bool isDragging = false;
    float dragDistance = 0.0f;
    cyclone::VerletParticle* hitParticle = nullptr;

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

            Vector2 mouse = GetMousePosition();
            

            // For Dragging
            for (int j = 0; j < theCloth.getAnchorParticles().size(); j++)
            {
                cyclone::VerletParticle* p = theCloth.getAnchorParticles()[j];

                RayCollision anchorDrag = GetRayCollisionSphere(ray, ew::CTR(theCloth.getAnchorParticles()[j]->getCurrentPosition()), 3);

                if (anchorDrag.hit)
                {
                    hitParticle = p;

                    isDragging = true;
                    dragDistance = Vector3Distance(camera.position, ew::CTR(hitParticle->getCurrentPosition()));
                }
            }
            if (isDragging)
            {
                Vector3 targetPos = ray.position + ray.direction * dragDistance;

                hitParticle->setCurrentPosition(ew::RTC(targetPos));
                hitParticle->setPreviousPosition(ew::RTC(targetPos));
            }

            // For Cutting and Tearing
            for (int i = 0; i < theCloth.getSticks().size(); i++)
            {

                cyclone::Stick* s = theCloth.getSticks()[i];

/*                if (!s->getIsActive()) continue;

                // Check for Tearing
                if (s->getDistance() + 1 < s->getLength())
                {
                    s->Break();
                }*/

                Vector2 a = GetWorldToScreen(ew::CTR(s->getParticleOne()->getCurrentPosition()), camera);
                Vector2 b = GetWorldToScreen(ew::CTR(s->getParticleTwo()->getCurrentPosition()), camera);




                if (!isDragging)
                {
                    // This way of cutting involves checking if the mouse clicked close to an end of a stick and break the sticks thats in the mouse's radius
                    // a and b = particle positions converted from world space to screen pixels to compare the position directly with the mouse position since the mouse position is also in screen pixels
                    // Vector2Distance gets the distance between the mouse and each stick's end that is within a radius
                    // (this is the equivalent to the Pikuma article source from the doc)
                    if (Vector2Distance(a, mouse) < mouseRadius || Vector2Distance(b, mouse) < mouseRadius)
                    {
                        s->Break();
                    }

                    // This way involves cutting the actual sticks individually
                    RayCollision rayCollision = GetRayCollisionMesh(ray, stickMesh, GetStickTransform(ew::CTR(s->getParticleOne()->getCurrentPosition()), ew::CTR(s->getParticleTwo()->getCurrentPosition())));
                    if (rayCollision.hit)
                    {
                        s->Break();
                    }
                }
            }

            
        }
        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
        {
            isDragging = false;
        }


        // Integrating the Cloth (fixed timestep becuse using verlet particles)
        while (accumulator > fixedTimeStep)
        {
            theCloth.integrate(fixedTimeStep);
            accumulator -= fixedTimeStep;
        }


        for (int i = 0; i < theCloth.getSticks().size(); i++)
        {

            cyclone::Stick* s = theCloth.getSticks()[i];

            if (!s->getIsActive()) continue;

            // Check for Tearing
            if (s->getDistance() > s->getLength() * 1.2f)
            {
                s->Break();
            }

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
            DrawSphere(ew::CTR(theCloth.getParticles()[i]->getCurrentPosition()), 0.5, RED);
        }

        // Drawing the Sticks
        for (int i = 0; i < theCloth.getSticks().size(); i++)
        {
            if (theCloth.getSticks()[i]->getIsActive())
            {
               DrawMesh(stickMesh, stickMaterial, GetStickTransform(ew::CTR(theCloth.getSticks()[i]->getParticleOne()->getCurrentPosition()), ew::CTR(theCloth.getSticks()[i]->getParticleTwo()->getCurrentPosition())));
            }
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
#include "UIManager.h"
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <algorithm>
#include <cstring>
#include <cstdio>
#include <string>

// ---- Init / Shutdown -------------------------------------------------------

bool UIManager::init(GLFWwindow* window) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding  = 6.0f;
    style.FrameRounding   = 4.0f;
    style.GrabRounding    = 4.0f;
    style.ItemSpacing     = {8.0f, 6.0f};
    style.FramePadding    = {6.0f, 4.0f};

    ImVec4* c = style.Colors;
    c[ImGuiCol_WindowBg]      = {0.10f,0.11f,0.13f,0.92f};
    c[ImGuiCol_Header]        = {0.20f,0.40f,0.70f,0.60f};
    c[ImGuiCol_HeaderHovered] = {0.25f,0.50f,0.80f,0.80f};
    c[ImGuiCol_Button]        = {0.20f,0.40f,0.70f,0.60f};
    c[ImGuiCol_ButtonHovered] = {0.25f,0.50f,0.80f,0.80f};
    c[ImGuiCol_ButtonActive]  = {0.15f,0.30f,0.60f,1.00f};
    c[ImGuiCol_SliderGrab]    = {0.30f,0.60f,0.95f,1.00f};
    c[ImGuiCol_CheckMark]     = {0.30f,0.70f,0.95f,1.00f};
    c[ImGuiCol_Tab]           = {0.15f,0.25f,0.45f,0.90f};
    c[ImGuiCol_TabHovered]    = {0.25f,0.50f,0.80f,0.90f};
    c[ImGuiCol_TabActive]     = {0.20f,0.40f,0.70f,1.00f};

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 450");
    return true;
}

void UIManager::shutdown() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}

bool UIManager::wantCaptureMouse()    const { return ImGui::GetIO().WantCaptureMouse;    }
bool UIManager::wantCaptureKeyboard() const { return ImGui::GetIO().WantCaptureKeyboard; }

// ---- Frame -----------------------------------------------------------------

void UIManager::drawAll(Scene& scene, PhysicsWorld& physics,
                         RenderSettings& rs, Database& db)
{
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    drawMenuBar(scene, physics, db);
    if (winSceneParams_) drawSceneParams(physics, rs);
    if (winObjectList_)  drawObjectList(scene);
    if (winProperties_)  drawProperties(scene);
    if (winSaveLoad_)    drawSaveLoad(scene, physics, db);

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

// ---- Menu Bar --------------------------------------------------------------

void UIManager::drawMenuBar(Scene& scene, PhysicsWorld& physics, Database& db) {
    if (!ImGui::BeginMainMenuBar()) return;

    if (ImGui::BeginMenu("Szene")) {
        if (ImGui::MenuItem("Alle löschen", "C")) scene.clearAll();
        if (ImGui::MenuItem("Geschwindigkeiten reset", "R")) {
            for (auto& o : scene.objects) { o.velocity = {}; o.angularVelocity = {}; }
        }
        ImGui::Separator();
        if (ImGui::BeginMenu("Szenarien laden")) {
            if (ImGui::MenuItem("Kugel auf schiefer Ebene")) scene.loadScenarioBallRamp();
            if (ImGui::MenuItem("Windtest"))                  scene.loadScenarioWindTest();
            if (ImGui::MenuItem("Freier Fall (Luftwiderstand)"))scene.loadScenarioFreeFall();
            if (ImGui::MenuItem("Viele Objekte (Stresstest)")) scene.loadScenarioManyObjects();
            ImGui::EndMenu();
        }
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Fenster")) {
        ImGui::MenuItem("Szenen-Parameter",  nullptr, &winSceneParams_);
        ImGui::MenuItem("Objekt-Liste",      nullptr, &winObjectList_);
        ImGui::MenuItem("Eigenschaften",     nullptr, &winProperties_);
        ImGui::MenuItem("Speichern/Laden",   nullptr, &winSaveLoad_);
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Simulation")) {
        if (ImGui::MenuItem(physics.settings.paused ? "Fortsetzen" : "Pausieren", "Space"))
            physics.settings.paused ^= true;
        ImGui::EndMenu();
    }

    ImGui::SetCursorPosX(ImGui::GetWindowWidth() - 140);
    ImGui::Text("FPS: %.0f  |  Obj: %d",
                ImGui::GetIO().Framerate, (int)scene.objects.size());

    ImGui::EndMainMenuBar();
}

// ---- Fenster 1: Szenen-Parameter -------------------------------------------

void UIManager::drawSceneParams(PhysicsWorld& physics, RenderSettings& rs) {
    ImGui::SetNextWindowSize({330, 440}, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos ({10,  30},  ImGuiCond_FirstUseEver);

    if (!ImGui::Begin("Szenen-Parameter", &winSceneParams_)) { ImGui::End(); return; }

    // Play/Pause/Reset row
    ImGui::SeparatorText("Simulation");
    if (physics.settings.paused) {
        ImGui::PushStyleColor(ImGuiCol_Button, {0.1f,0.6f,0.1f,1});
        if (ImGui::Button("▶  Play",  {80,0})) physics.settings.paused = false;
        ImGui::PopStyleColor();
    } else {
        ImGui::PushStyleColor(ImGuiCol_Button, {0.6f,0.4f,0.1f,1});
        if (ImGui::Button("⏸ Pause",  {80,0})) physics.settings.paused = true;
        ImGui::PopStyleColor();
    }
    ImGui::SameLine();
    if (ImGui::Button("Zeit 1×", {80,0}))
        physics.settings.timeScale = 1.0f;

    ImGui::Spacing();
    ImGui::SeparatorText("Physik");
    ImGui::SliderFloat("Schwerkraft (m/s²)", &physics.settings.gravity,  0.0f, 25.0f, "%.2f");
    ImGui::SliderFloat("Zeitskala",          &physics.settings.timeScale, 0.0f,  5.0f, "%.2f");

    if (ImGui::BeginTable("physPresets", 4, ImGuiTableFlags_None)) {
        ImGui::TableNextRow();
        ImGui::TableNextColumn(); if (ImGui::SmallButton("Zeitlupe")) physics.settings.timeScale = 0.25f;
        ImGui::TableNextColumn(); if (ImGui::SmallButton("Normal"))   physics.settings.timeScale = 1.00f;
        ImGui::TableNextColumn(); if (ImGui::SmallButton("2×"))       physics.settings.timeScale = 2.00f;
        ImGui::TableNextColumn(); if (ImGui::SmallButton("Mond"))     physics.settings.gravity   = 1.62f;
        ImGui::EndTable();
    }

    ImGui::Spacing();
    ImGui::SeparatorText("Wind");
    ImGui::SliderFloat("X", &physics.settings.wind.x, -30.f, 30.f, "%.1f m/s");
    ImGui::SliderFloat("Y", &physics.settings.wind.y, -10.f, 10.f, "%.1f m/s");
    ImGui::SliderFloat("Z", &physics.settings.wind.z, -30.f, 30.f, "%.1f m/s");
    float ws = glm::length(physics.settings.wind);
    ImGui::Text("Windstärke: %.1f m/s  (%.1f km/h)", ws, ws * 3.6f);
    ImGui::SameLine();
    if (ImGui::SmallButton("Kein Wind")) physics.settings.wind = {};

    ImGui::Spacing();
    ImGui::SeparatorText("Licht");
    ImGui::SliderFloat3("Richtung", &rs.lightDir.x, -1.f, 1.f);
    ImGui::ColorEdit3("Lichtfarbe", &rs.lightColor.r);
    ImGui::SliderFloat("Ambient",   &rs.ambientStrength, 0.0f, 1.0f);

    ImGui::Spacing();
    ImGui::SeparatorText("Rendering");
    ImGui::Checkbox("Schatten",    &rs.showShadows);    ImGui::SameLine();
    ImGui::Checkbox("Gitter",      &rs.showGrid);       ImGui::SameLine();
    ImGui::Checkbox("Vektoren",    &rs.showVectors);    ImGui::SameLine();
    ImGui::Checkbox("Spur",        &rs.showTrajectory);

    ImGui::End();
}

// ---- Fenster 2: Objekt-Liste -----------------------------------------------

void UIManager::drawObjectList(Scene& scene) {
    ImGui::SetNextWindowSize({300, 500}, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos ({10,  480}, ImGuiCond_FirstUseEver);

    if (!ImGui::Begin("Objekt-Liste", &winObjectList_)) { ImGui::End(); return; }

    // --- Objekt hinzufügen ---
    ImGui::SeparatorText("Objekt hinzufügen");

    const char* shapes[] = {"Kugel","Würfel","Zylinder","Kegel","Kapsel","Eigene Form (OBJ)"};
    ImGui::SetNextItemWidth(-1);
    ImGui::Combo("##shape", &addShape_, shapes, 6);

    ImGui::InputText("Name##addname", addName_, sizeof(addName_));

    // OBJ path input only for custom mesh
    bool isCustom = (addShape_ == 5);
    if (isCustom) {
        ImGui::TextColored({0.9f,0.8f,0.3f,1}, "OBJ-Datei (Blender Export):");
        ImGui::SetNextItemWidth(-1);
        ImGui::InputText("##objpath", addObjPath_, sizeof(addObjPath_));
        ImGui::TextDisabled("Pfad zur .obj Datei eingeben");
        ImGui::TextDisabled("(Blender: File > Export > Wavefront .obj)");
    }

    ImGui::SliderInt("Anzahl", &addCount_, 1, 30);
    if (addCount_ > 1)
        ImGui::SliderFloat("Streuung (m)", &addSpread_, 0.5f, 25.f, "%.1f");

    bool canAdd = !isCustom || (addObjPath_[0] != '\0');
    if (!canAdd) ImGui::BeginDisabled();

    if (ImGui::Button("Hinzufügen", {-1, 0})) {
        ShapeType st = (ShapeType)addShape_;
        if (addCount_ == 1) {
            auto& obj = scene.addObject(st, addName_);
            if (isCustom) obj.meshPath = addObjPath_;
        } else {
            scene.addBatch(st, addCount_, {0, 5, 0}, addSpread_);
            if (isCustom)
                for (auto& o : scene.objects)
                    if (o.meshPath.empty() && o.shape == ShapeType::CustomMesh)
                        o.meshPath = addObjPath_;
        }
    }

    if (!canAdd) {
        ImGui::EndDisabled();
        ImGui::TextColored({1,0.4f,0.4f,1}, "OBJ-Pfad fehlt!");
    }

    // --- Szenarien ---
    ImGui::Spacing();
    ImGui::SeparatorText("Szenarien spawnen");

    if (ImGui::BeginTable("scenarios", 2, ImGuiTableFlags_None)) {
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        if (ImGui::Button("Schiefe Ebene", {-1,0})) scene.loadScenarioBallRamp();
        ImGui::TableNextColumn();
        if (ImGui::Button("Windtest",      {-1,0})) scene.loadScenarioWindTest();
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        if (ImGui::Button("Freier Fall",   {-1,0})) scene.loadScenarioFreeFall();
        ImGui::TableNextColumn();
        if (ImGui::Button("Chaos (50)",    {-1,0})) scene.loadScenarioManyObjects();
        ImGui::EndTable();
    }

    // --- Objekt-Liste ---
    ImGui::Spacing();
    ImGui::SeparatorText("Aktive Objekte");
    ImGui::TextDisabled("LK=Auswählen | RK=Menü");

    if (ImGui::BeginChild("ObjList", {0, 0}, true)) {
        int toRemove = -1;
        for (auto& obj : scene.objects) {
            ImGui::PushID(obj.id);

            // Color dot
            ImVec4 col = {obj.material.color.r,obj.material.color.g,obj.material.color.b,1};
            ImGui::ColorButton("##dot", col, ImGuiColorEditFlags_NoTooltip, {10,14});
            ImGui::SameLine();

            bool sel = obj.selected;
            if (ImGui::Selectable(obj.name.c_str(), sel,
                                  ImGuiSelectableFlags_SpanAllColumns, {0,0}))
                scene.selectById(obj.id, true);

            if (ImGui::BeginPopupContextItem()) {
                if (ImGui::MenuItem("Auswählen"))            scene.selectById(obj.id,true);
                if (ImGui::MenuItem("Duplizieren"))          { scene.selectById(obj.id,true); scene.duplicateSelected(); }
                if (ImGui::MenuItem("Löschen", "Del"))       toRemove = obj.id;
                ImGui::Separator();
                if (ImGui::MenuItem(obj.isStatic ? "Dynamisch machen" : "Statisch machen"))
                    { obj.isStatic = !obj.isStatic; obj.updateInertia(); }
                ImGui::EndPopup();
            }

            ImGui::SameLine(200);
            ImGui::TextDisabled("%s%s", shapeTypeName(obj.shape), obj.isStatic ? " [S]" : "");
            ImGui::PopID();
        }
        if (toRemove >= 0) scene.removeObject(toRemove);
    }
    ImGui::EndChild();

    ImGui::End();
}

// ---- Fenster 3: Eigenschaften ----------------------------------------------

void UIManager::drawProperties(Scene& scene) {
    ImGui::SetNextWindowSize({330, 500}, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos ({1270, 30}, ImGuiCond_FirstUseEver);

    if (!ImGui::Begin("Eigenschaften", &winProperties_)) { ImGui::End(); return; }

    SceneObject* obj = scene.getSelected();
    if (!obj) {
        ImGui::TextDisabled("Kein Objekt ausgewählt.");
        ImGui::End();
        return;
    }

    ImGui::SeparatorText(obj->name.c_str());

    char nameBuf[128];
    strncpy(nameBuf, obj->name.c_str(), sizeof(nameBuf)-1);
    nameBuf[sizeof(nameBuf)-1] = '\0';
    if (ImGui::InputText("Name##prop", nameBuf, sizeof(nameBuf)))
        obj->name = nameBuf;

    bool staticChanged = false;
    staticChanged |= ImGui::Checkbox("Statisch",  &obj->isStatic);
    ImGui::SameLine();
    ImGui::Checkbox("Vektoren zeigen", &obj->showVectors);
    ImGui::SameLine();
    ImGui::Checkbox("Spur",   &obj->recordTrajectory);
    if (staticChanged) obj->updateInertia();

    // OBJ-Pfad bei Custom Mesh
    if (obj->shape == ShapeType::CustomMesh) {
        ImGui::SeparatorText("Mesh-Datei");
        char meshBuf[512];
        strncpy(meshBuf, obj->meshPath.c_str(), sizeof(meshBuf)-1);
        meshBuf[sizeof(meshBuf)-1] = '\0';
        if (ImGui::InputText("OBJ-Pfad##mesh", meshBuf, sizeof(meshBuf)))
            obj->meshPath = meshBuf;
    }

    ImGui::Spacing();
    ImGui::SeparatorText("Transform");
    bool xformChanged = false;
    xformChanged |= ImGui::DragFloat3("Position",  &obj->position.x, 0.05f);
    xformChanged |= ImGui::DragFloat3("Skalierung",&obj->scale.x,    0.01f, 0.01f, 50.f);
    if (xformChanged) obj->updateInertia();

    ImGui::Spacing();
    ImGui::SeparatorText("Physik");
    bool physChanged = false;
    physChanged |= ImGui::SliderFloat("Masse (kg)",        &obj->mass,              0.01f, 200.f,  "%.2f");
    physChanged |= ImGui::SliderFloat("Reibung",           &obj->friction,           0.0f,   1.f,  "%.2f");
    physChanged |= ImGui::SliderFloat("Elastizität",       &obj->restitution,        0.0f,   1.f,  "%.2f");
    physChanged |= ImGui::SliderFloat("Luftwiderstand",    &obj->dragCoefficient,    0.0f,   2.f,  "%.2f");

    // Show shape's physical Cd as info
    float cdValues[] = {0.47f, 1.05f, 0.82f, 0.50f, 0.47f, 0.80f};
    int si = (int)obj->shape; if (si > 5) si = 5;
    ImGui::TextDisabled("  Cd der Form: %.2f  ×  Faktor: %.2f  =  Cd eff: %.2f",
                         cdValues[si], obj->dragCoefficient, cdValues[si]*obj->dragCoefficient);

    physChanged |= ImGui::SliderFloat("Lin. Dämpfung",  &obj->linearDamping,  0.0f, 0.5f, "%.3f");
    physChanged |= ImGui::SliderFloat("Ang. Dämpfung",  &obj->angularDamping, 0.0f, 0.5f, "%.3f");
    if (physChanged) obj->updateInertia();

    ImGui::Spacing();
    ImGui::SeparatorText("Zustand");
    float speed = glm::length(obj->velocity);
    float omg   = glm::length(obj->angularVelocity);
    ImGui::Text("Geschw.:  (%.2f, %.2f, %.2f)  |%.2f| m/s",
                obj->velocity.x, obj->velocity.y, obj->velocity.z, speed);
    ImGui::Text("Rotation: |%.2f| rad/s", omg);

    // Kinetic energy display
    float Ekin = 0.5f * obj->mass * speed * speed;
    ImGui::TextColored({0.9f,0.8f,0.3f,1}, "Ekin = %.2f J", Ekin);

    ImGui::Spacing();
    ImGui::SeparatorText("Kraft / Impuls anwenden");
    ImGui::DragFloat3("Kraft-Vektor", &forceVec_.x, 0.5f, -500.f, 500.f);
    ImGui::Checkbox("Einmalig (Impuls)", &forceOnce_);
    if (ImGui::Button("Anwenden", {100,0})) {
        if (forceOnce_) obj->applyImpulse(forceVec_, obj->position);
        else            obj->applyForce(forceVec_);
    }
    ImGui::SameLine();
    if (ImGui::Button("Stop")) { obj->velocity = {}; obj->angularVelocity = {}; }
    ImGui::SameLine();
    if (ImGui::Button("Spur löschen")) obj->trajectory.clear();

    ImGui::Spacing();
    ImGui::SeparatorText("Material");
    ImGui::ColorEdit3("Farbe", &obj->material.color.r);

    ImGui::End();
}

// ---- Fenster 4: Speichern / Laden ------------------------------------------

void UIManager::refreshSceneList(Database& db) {
    savedScenes_.clear();
    for (const auto& s : db.listScenes())
        savedScenes_.push_back({s.id, s.name, s.createdAt});
}

void UIManager::drawSaveLoad(Scene& scene, PhysicsWorld& physics, Database& db) {
    ImGui::SetNextWindowSize({330, 380}, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos ({1270,540}, ImGuiCond_FirstUseEver);

    if (!ImGui::Begin("Speichern / Laden", &winSaveLoad_)) { ImGui::End(); return; }

    if (!db.isOpen()) {
        ImGui::TextColored({1,0.4f,0.4f,1}, "Datenbank nicht verbunden.");
        ImGui::End();
        return;
    }

    ImGui::SeparatorText("Szene speichern");
    ImGui::SetNextItemWidth(-80);
    ImGui::InputText("##savename", saveName_, sizeof(saveName_));
    ImGui::SameLine();
    if (ImGui::Button("Speichern")) {
        if (db.saveScene(saveName_, scene.objects, physics.settings))
            refreshSceneList(db);
    }

    ImGui::Spacing();
    ImGui::SeparatorText("Gespeicherte Szenen");
    if (ImGui::Button("Aktualisieren")) refreshSceneList(db);
    ImGui::SameLine();
    ImGui::TextDisabled("(%d gespeichert)", (int)savedScenes_.size());

    if (ImGui::BeginChild("SavedList", {0, 200}, true)) {
        int toDelete = -1;
        for (auto& s : savedScenes_) {
            ImGui::PushID(s.id);
            ImGui::Text("[%d] %s", s.id, s.name.c_str());
            ImGui::SameLine(180);
            if (ImGui::SmallButton("Laden")) {
                scene.clearAll();
                db.loadScene(s.id, scene.objects, physics.settings);
                scene.nextId = (int)scene.objects.size() + 1;
            }
            ImGui::SameLine();
            if (ImGui::SmallButton("X")) toDelete = s.id;
            ImGui::TextDisabled("   %s", s.date.c_str());
            ImGui::Separator();
            ImGui::PopID();
        }
        if (toDelete >= 0) { db.deleteScene(toDelete); refreshSceneList(db); }
    }
    ImGui::EndChild();

    ImGui::Spacing();
    ImGui::SeparatorText("Objekt-Template");
    SceneObject* sel = scene.getSelected();
    if (sel) {
        static char tplName[64] = {};
        if (tplName[0] == '\0') strncpy(tplName, sel->name.c_str(), sizeof(tplName)-1);
        ImGui::InputText("##tplname", tplName, sizeof(tplName));
        ImGui::SameLine();
        if (ImGui::Button("Als Template")) db.saveTemplate(tplName, *sel);
    } else {
        ImGui::TextDisabled("Objekt auswählen um Template zu speichern.");
    }

    ImGui::End();
}

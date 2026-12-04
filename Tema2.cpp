#include "lab_m1/Tema2/Tema2.h"
#include <vector>
#include <iostream>

using namespace std;
using namespace m1;

Tema2::Tema2() {}
Tema2::~Tema2() {}

void Tema2::Init()
{
    // cuburi (biomuri si tren)
    meshes["box_field"] = CreateBox("box_field", colorField);
    meshes["box_water"] = CreateBox("box_water", colorWater);
    meshes["box_mountain"] = CreateBox("box_mountain", colorMountain);
    meshes["box_green"] = CreateBox("box_green", colorLocoGreen);
    meshes["box_yellow"] = CreateBox("box_yellow", colorYellow);
    meshes["box_black"] = CreateBox("box_black", glm::vec3(0.1f));

    // sfere (roti si boiler)
    meshes["sphere_blue"] = CreateSphere("sphere_blue", colorLocoBlue);
    meshes["sphere_red"] = CreateSphere("sphere_red", colorRed);

    // 1. garile
    meshes["box_station1"] = CreateBox("box_station1", colorStationBlue);
    meshes["box_station2"] = CreateBox("box_station2", colorStationOrange);
    meshes["box_station3"] = CreateBox("box_station3", colorStationGrey);

    stations.clear();
    // gara 1 campie (langa sina 1: x = -25)
    stations.push_back({ glm::vec3(-29.0f, 0, -5.0f), "box_station1", glm::vec3(3.0f, 4.0f, 8.0f) });

    // gara 2 la munte (langa sina 2: z = 15)
    stations.push_back({ glm::vec3(-12.0f, 0, 19.0f), "box_station2", glm::vec3(6.0f, 3.0f, 4.0f) });

    // gara 3 langa rau (langa sina 5: x = 15)
    stations.push_back({ glm::vec3(19.0f, 0, -5.0f), "box_station3", glm::vec3(3.0f, 2.0f, 10.0f) });

    trainProgress = 0;
    trainSpeed = 0.5f;
    currentRailIndex = 0;


    // 1. incepe din campie
    railRoad.push_back({ glm::vec3(-25, 0, -20), glm::vec3(-25, 0, 15), 0 });

    // 2. ajunge la tunel (Traverseaza Muntele in Stanga-Sus)
    // coordonatele j > 4 si i < -5 sunt maro, deci trecem prin ele
    railRoad.push_back({ glm::vec3(-25, 0, 15), glm::vec3(0, 0, 15), 2 });

    // 3. coborare prin centrul hartii
    railRoad.push_back({ glm::vec3(0, 0, 15), glm::vec3(0, 0, -15), 0 });

    // 4. dreapta spre Rau, se face POD
    railRoad.push_back({ glm::vec3(0, 0, -15), glm::vec3(15, 0, -15), 1 });

    // 5. dreapta jos Rau, se face pod
    // Raul are la j intre -5 si -3 (z intre -10 si -6)
    railRoad.push_back({ glm::vec3(15, 0, -15), glm::vec3(15, 0, 5), 1 });

    // 6. colt dreapta-sus
    railRoad.push_back({ glm::vec3(15, 0, 5), glm::vec3(25, 0, 5), 1 });

    // 7. inchidere circuit inapoi la start
    railRoad.push_back({ glm::vec3(25, 0, 5), glm::vec3(25, 0, -25), 0 });
    railRoad.push_back({ glm::vec3(25, 0, -25), glm::vec3(-25, 0, -25), 1 });
    railRoad.push_back({ glm::vec3(-25, 0, -25), glm::vec3(-25, 0, -20), 0 });

    // initializare drezina
    drezinaProgress = 0;
    drezinaRailIndex = 0; // incepem de la primul segment de sina
    elapsedTime = 0;      // pentru animatia manetei

	damageSpawnTimer = 0.0f; // generez segment stricat dupa un timp

    {
        Shader* shader = new Shader("DamageShader");

        shader->AddShader(PATH_JOIN(window->props.selfDir, "src", "lab_m1", "Tema2", "shaders", "DamageShader.VS.glsl"), GL_VERTEX_SHADER);
        shader->AddShader(PATH_JOIN(window->props.selfDir, "src", "lab_m1", "Tema2", "shaders", "DamageShader.FS.glsl"), GL_FRAGMENT_SHADER);

        shader->CreateAndLink();
        shaders[shader->GetName()] = shader; // adauga in colectia de shadere
    }

    isWaitingAtStation = false;
    stationWaitTimer = 0.0f;
    targetStationIndex = 0;

    if (!stations.empty()) {
        targetStationIndex = rand() % stations.size();
    }

	// stare joc initiala
    isGameOver = false;

    // text renderer-ul
    glm::ivec2 resolution = window->GetResolution();
    textRenderer = new gfxc::TextRenderer(window->props.selfDir, resolution.x, resolution.y);
    textRenderer->Load(PATH_JOIN(window->props.selfDir, "assets", "fonts", "Hack-Bold.ttf"), 72);
}

void Tema2::Update(float deltaTimeSeconds)
{
    if (isGameOver) {
        textRenderer->RenderText("GAME OVER", 450.0f, 300.0f, 1.0f, glm::vec3(1, 1, 1));
        textRenderer->RenderText("Mai baga o fisa!", 500.0f, 380.0f, 0.5f, glm::vec3(1, 1, 1));
        return; // oprim jocul
    }

	elapsedTime += deltaTimeSeconds;

    if (!railRoad.empty() && !stations.empty()) {

        if (isWaitingAtStation) {
            // 1. trenul stationeaza 10 secunde
            stationWaitTimer += deltaTimeSeconds;
            if (stationWaitTimer >= 10.0f) {
                isWaitingAtStation = false;
                stationWaitTimer = 0.0f;

                // alege o noua destinatie random diferita
                int nextStation;
                do {
                    nextStation = rand() % stations.size();
                } while (nextStation == targetStationIndex && stations.size() > 1);
                targetStationIndex = nextStation;

                //cout << "plecam spre Gara " << (targetStationIndex + 1) << endl;
            }
        }
        else {
            // 2. Verificam daca am ajuns la gara destinatie
            // Calculam distanta dintre tren si gara tinta
            float distToStation = glm::distance(trainPos, stations[targetStationIndex].position);

            // oprim trenul ca am ajuns la gara
            if (distToStation < 6.0f) {
                isWaitingAtStation = true;
                //cout << "am ajuns in gara " << (targetStationIndex + 1) << endl;
            }
            else {
                // trenul merge normal doar daca sina nu e avariata, deltaTime timpul dintre frameuri
                if (!railRoad[currentRailIndex].isDamaged) {
                    trainProgress += deltaTimeSeconds * trainSpeed;
                }
            }
        }

        if (trainProgress >= 1.0f) {
            trainProgress = 0;
            currentRailIndex = (currentRailIndex + 1) % railRoad.size();
        }
        // interpolare liniara, trainProgress determina cat de avansati suntem pe sina respectiva
        Rail r = railRoad[currentRailIndex];
        trainPos = glm::mix(r.startPos, r.endPos, trainProgress);

        glm::vec3 direction = glm::normalize(r.endPos - r.startPos);
        float angle = atan2(direction.x, direction.z);

        DrawTerrain();
        DrawRails();
        DrawStations();

        glm::mat4 baseMatrix = glm::mat4(1);
        baseMatrix = glm::translate(baseMatrix, trainPos + glm::vec3(0, 0.2f, 0));
        baseMatrix = glm::rotate(baseMatrix, angle, glm::vec3(0, 1, 0));

        RenderLocomotive(baseMatrix);
        RenderWagon(glm::translate(baseMatrix, glm::vec3(0, 0, -3.0f)));
    }



	// ne ferim de out of bounds
    if (drezinaRailIndex >= railRoad.size()) drezinaRailIndex = 0;

    // calculez pozitia si orientarea drezinei (WS va muta drezinaProgress)
    Rail rd = railRoad[drezinaRailIndex];
    drezinaPos = glm::mix(rd.startPos, rd.endPos, drezinaProgress);
    glm::vec3 dir = glm::normalize(rd.endPos - rd.startPos);
    float angle = atan2(dir.x, dir.z);

    // actualizam camera
    glm::vec3 cameraPos = drezinaPos - dir * cameraDistance + glm::vec3(0, cameraHeight, 0);
    GetSceneCamera()->SetPosition(cameraPos);
    GetSceneCamera()->SetRotation(glm::vec3(glm::radians(-20.0f), angle + glm::radians(180.0f), 0));
    GetSceneCamera()->Update();

    // randam drezina
    glm::mat4 drezinaMatrix = glm::translate(glm::mat4(1), drezinaPos + glm::vec3(0, 0.2f, 0));
    drezinaMatrix = glm::rotate(drezinaMatrix, angle, glm::vec3(0, 1, 0));
    RenderDrezina(drezinaMatrix);

	// gestionam avariile pe sine
    damageSpawnTimer += deltaTimeSeconds;

    if (damageSpawnTimer >= 8.0f) { // la fiecare 8 secunde se strica
        damageSpawnTimer = 0;
        int randomIndex = rand() % railRoad.size();
        railRoad[randomIndex].isDamaged = true;
        railRoad[randomIndex].damageTimer = 0; // resetam timpul de asteptare al trenului
    }

    // verificare Game Over 50% sine stricate
    int damagedCount = 0;
    for (const auto& r : railRoad) {
        if (r.isDamaged) damagedCount++;
    }

    if (damagedCount > railRoad.size() * 0.5f) {
		isGameOver = true;
    }
}

void Tema2::DrawTerrain()
{
    for (int i = -15; i < 15; i++) {
        for (int j = -15; j < 15; j++) {
            glm::mat4 modelMatrix = glm::mat4(1);
            modelMatrix = glm::translate(modelMatrix, glm::vec3(i * 2, -0.05f, j * 2));
            modelMatrix = glm::scale(modelMatrix, glm::vec3(2.0f, 0.1f, 2.0f));

            // setez mesh-ul default: Campie
            string meshName = "box_field";

            // 1. logica pentru munte (maro)
            if (i < -5 && j > 4) {
                meshName = "box_mountain";
            }

            // 2. Logica pentru rau (albastru)
            if (i >= 4 && i <= 6 && j < -4) {
                meshName = "box_water";
            }
            if (j >= -5 && j <= -3 && i >= 4 && i < 12) {
                meshName = "box_water";
            }
            if (i >= 10 && i <= 12 && j > -5 && j < 6) {
                meshName = "box_water";
            }
            if (j >= 5 && j <= 7 && i >= 10) {
                meshName = "box_water";
            }

            RenderMesh(meshes[meshName], shaders["VertexColor"], modelMatrix);
        }
    }
}

void Tema2::DrawStations()
{
    for (const auto& s : stations) {
        glm::mat4 modelMatrix = glm::mat4(1);
        // pozitionez gara
        modelMatrix = glm::translate(modelMatrix, s.position + glm::vec3(0, s.scale.y / 2.0f, 0));
        modelMatrix = glm::scale(modelMatrix, s.scale);

        RenderMesh(meshes[s.meshName], shaders["VertexColor"], modelMatrix);
    }
}

void Tema2::DrawRails()
{
    for (auto& r : railRoad) {
        glm::vec3 center = (r.startPos + r.endPos) * 0.5f;
        glm::vec3 diff = r.endPos - r.startPos;
        float length = glm::length(diff);
        float angle = atan2(diff.x, diff.z);

        glm::mat4 baseMatrix = glm::mat4(1);
        baseMatrix = glm::translate(baseMatrix, center);
        baseMatrix = glm::rotate(baseMatrix, angle, glm::vec3(0, 1, 0));

        // alegem shader, daca e stricata, folosim DamageShader
        Shader* shader = r.isDamaged ? shaders["DamageShader"] : shaders["VertexColor"];
        shader->Use();

        // trimitem datele despre avarie catre shader
        glUniform1i(glGetUniformLocation(shader->program, "isDamaged"), r.isDamaged ? 1 : 0);
        glUniform1f(glGetUniformLocation(shader->program, "time"), elapsedTime);

        if (r.type == 0) {
            // SINE NORMALE
            RenderMesh(meshes["box_black"], shader, glm::scale(baseMatrix, glm::vec3(0.6f, 0.05f, length)));
        }
        else if (r.type == 1) {
            // pod (3 bari)
            float spacing = 0.22f;
            for (float offset : {-spacing, 0.0f, spacing}) {
                glm::mat4 m = glm::translate(baseMatrix, glm::vec3(offset, 0.02f, 0));
                RenderMesh(meshes["box_black"], shader, glm::scale(m, glm::vec3(0.12f, 0.12f, length)));
            }
        }
        else if (r.type == 2) {
            // tunel (2 bari si intre alte bari)
            for (float offset : {-0.25f, 0.25f}) {
                glm::mat4 m = glm::translate(baseMatrix, glm::vec3(offset, 0.1f, 0));
                RenderMesh(meshes["box_black"], shader, glm::scale(m, glm::vec3(0.1f, 0.15f, length)));
            }
            float step = 0.8f;
            for (int i = 0; i <= (int)(length / step); i++) {
                glm::mat4 m = glm::translate(baseMatrix, glm::vec3(0, 0.05f, -length / 2.0f + i * step));
                RenderMesh(meshes["box_black"], shader, glm::scale(m, glm::vec3(0.8f, 0.08f, 0.3f)));
            }
        }
    }
}

void Tema2::RenderLocomotive(const glm::mat4& baseMatrix)
{
    // cabina vatmanului
    {
        glm::mat4 matrix = baseMatrix;
        matrix = glm::translate(matrix, glm::vec3(0, 0.75f, -0.7f));
        matrix = glm::scale(matrix, glm::vec3(1.0f, 1.2f, 0.8f));
        RenderMesh(meshes["box_green"], shaders["VertexColor"], matrix);
    }

    // motor
    {
        glm::mat4 matrix = baseMatrix;
        // in fata cabinei
        matrix = glm::translate(matrix, glm::vec3(0, 0.45f, 0.35f));
        matrix = glm::scale(matrix, glm::vec3(0.45f, 0.45f, 1.4f));
        RenderMesh(meshes["sphere_blue"], shaders["VertexColor"], matrix);
    }

    // platforma locomotivei
    {
        glm::mat4 matrix = baseMatrix;
        matrix = glm::translate(matrix, glm::vec3(0, 0.15f, 0));
        matrix = glm::scale(matrix, glm::vec3(1.1f, 0.1f, 3.2f));
        RenderMesh(meshes["box_yellow"], shaders["VertexColor"], matrix);
    }

    // roti
    for (float z : {-1.1f, 0.0f, 1.1f}) {
        for (float x : {-0.5f, 0.5f}) {
            glm::mat4 matrix = baseMatrix;
            matrix = glm::translate(matrix, glm::vec3(x, 0.1f, z));
            matrix = glm::scale(matrix, glm::vec3(0.05f, 0.22f, 0.22f));
            RenderMesh(meshes["sphere_red"], shaders["VertexColor"], matrix);
        }
    }
}

void Tema2::RenderWagon(const glm::mat4& baseMatrix)
{
    // corp vagon
    {
        glm::mat4 matrix = baseMatrix;
        matrix = glm::translate(matrix, glm::vec3(0, 0.7f, 0));
        matrix = glm::scale(matrix, glm::vec3(1.0f, 0.9f, 2.3f));
        RenderMesh(meshes["box_green"], shaders["VertexColor"], matrix);
    }

    // platforma vagon
    {
        glm::mat4 matrix = baseMatrix;
        matrix = glm::translate(matrix, glm::vec3(0, 0.2f, 0));
        matrix = glm::scale(matrix, glm::vec3(1.1f, 0.1f, 2.5f));
        RenderMesh(meshes["box_yellow"], shaders["VertexColor"], matrix);
    }

    // roti vagon
    for (float z : {-0.9f, 0.9f}) {
        for (float x : {-0.5f, 0.5f}) {
            glm::mat4 matrix = baseMatrix;
            matrix = glm::translate(matrix, glm::vec3(x, 0.1f, z));
            matrix = glm::scale(matrix, glm::vec3(0.05f, 0.25f, 0.25f));
            RenderMesh(meshes["sphere_red"], shaders["VertexColor"], matrix);
        }
    }
}

void Tema2::RenderDrezina(const glm::mat4& baseMatrix) {
    // platforma 
    glm::mat4 m = glm::translate(baseMatrix, glm::vec3(0, 0.2f, 0));
    RenderMesh(meshes["box_station2"], shaders["VertexColor"], glm::scale(m, glm::vec3(1.2f, 0.2f, 1.8f)));

    // suport maneta
    m = glm::translate(baseMatrix, glm::vec3(0, 0.6f, 0));
    RenderMesh(meshes["box_station2"], shaders["VertexColor"], glm::scale(m, glm::vec3(0.3f, 0.8f, 0.3f)));

    // maneta
    float angle = sin(elapsedTime * 5.0f) * 0.5f; // animatia de balans
    m = glm::translate(baseMatrix, glm::vec3(0, 1.0f, 0));
    m = glm::rotate(m, angle, glm::vec3(1, 0, 0));
    RenderMesh(meshes["box_black"], shaders["VertexColor"], glm::scale(m, glm::vec3(1.5f, 0.1f, 0.1f)));

    // roti
    for (float z : {-0.6f, 0.6f}) {
        for (float x : {-0.55f, 0.55f}) {
            m = glm::translate(baseMatrix, glm::vec3(x, 0.1f, z));
            RenderMesh(meshes["box_black"], shaders["VertexColor"], glm::scale(m, glm::vec3(0.1f, 0.3f, 0.3f)));
        }
    }
}

void Tema2::OnInputUpdate(float deltaTime, int mods)
{
    float drezinaSpeed = 0.5f; // viteza cu care se deplaseaza pe segment

    // merg in fata
    if (window->KeyHold(GLFW_KEY_W)) {
        drezinaProgress += drezinaSpeed * deltaTime;

        // trec la segmentul urmator
        if (drezinaProgress >= 1.0f) {
            drezinaProgress = 0.0f;
            drezinaRailIndex = (drezinaRailIndex + 1) % railRoad.size();
        }
    }

    // merg in spate
    if (window->KeyHold(GLFW_KEY_S)) {
        drezinaProgress -= drezinaSpeed * deltaTime;

        // trecerea la segmentul anterior
        if (drezinaProgress <= 0.0f) {
            drezinaProgress = 1.0f;
            drezinaRailIndex--;
			// daca s la inceput de lista, merg la final
            if (drezinaRailIndex < 0) {
                drezinaRailIndex = (int)railRoad.size() - 1;
            }
        }
    }
}

void Tema2::OnKeyPress(int key, int mods)
{
	// repar sina 
    if (key == GLFW_KEY_F) {
        if (railRoad[drezinaRailIndex].isDamaged) {
            railRoad[drezinaRailIndex].isDamaged = false;
            railRoad[drezinaRailIndex].damageTimer = 0;
            cout << "Sina a fost reparata!" << endl;
        }
    }
}

// implementez cub manual
Mesh* Tema2::CreateBox(const std::string& name, glm::vec3 color) {
    vector<VertexFormat> vertices = {
        VertexFormat(glm::vec3(-0.5, -0.5,  0.5), color),
        VertexFormat(glm::vec3(0.5, -0.5,  0.5), color),
        VertexFormat(glm::vec3(-0.5,  0.5,  0.5), color),
        VertexFormat(glm::vec3(0.5,  0.5,  0.5), color),
        VertexFormat(glm::vec3(-0.5, -0.5, -0.5), color),
        VertexFormat(glm::vec3(0.5, -0.5, -0.5), color),
        VertexFormat(glm::vec3(-0.5,  0.5, -0.5), color),
        VertexFormat(glm::vec3(0.5,  0.5, -0.5), color),
    };
    vector<unsigned int> indices = {
        0, 1, 2, 1, 3, 2, 2, 3, 7, 2, 7, 6, 1, 7, 3, 1, 5, 7,
        6, 7, 4, 7, 5, 4, 0, 4, 1, 1, 4, 5, 2, 6, 4, 0, 2, 4
    };
    Mesh* mesh = new Mesh(name);
    mesh->InitFromData(vertices, indices);
    return mesh;
}

// implementez sfera manual
Mesh* Tema2::CreateSphere(const std::string& name, glm::vec3 color, int sectors, int stacks) {
    vector<VertexFormat> vertices;
    vector<unsigned int> indices;
    float pi = 3.14159f;
    for (int i = 0; i <= stacks; ++i) {
        float stackAngle = pi / 2 - i * pi / stacks;
        float xy = cosf(stackAngle);
        float z = sinf(stackAngle);
        for (int j = 0; j <= sectors; ++j) {
            float sectorAngle = j * 2 * pi / sectors;
            vertices.push_back(VertexFormat(glm::vec3(xy * cosf(sectorAngle), xy * sinf(sectorAngle), z), color));
        }
    }
    for (int i = 0; i < stacks; ++i) {
        int k1 = i * (sectors + 1);
        int k2 = k1 + sectors + 1;
        for (int j = 0; j < sectors; ++j, ++k1, ++k2) {
            if (i != 0) { indices.push_back(k1); indices.push_back(k2); indices.push_back(k1 + 1); }
            if (i != (stacks - 1)) { indices.push_back(k1 + 1); indices.push_back(k2); indices.push_back(k2 + 1); }
        }
    }
    Mesh* mesh = new Mesh(name);
    mesh->InitFromData(vertices, indices);
    return mesh;
}

void Tema2::RenderMesh(Mesh* mesh, Shader* shader, const glm::mat4& modelMatrix) {
    if (!mesh || !shader || !shader->program) return;
    shader->Use();
    glUniformMatrix4fv(shader->loc_view_matrix, 1, GL_FALSE, glm::value_ptr(GetSceneCamera()->GetViewMatrix()));
    glUniformMatrix4fv(shader->loc_projection_matrix, 1, GL_FALSE, glm::value_ptr(GetSceneCamera()->GetProjectionMatrix()));
    glUniformMatrix4fv(shader->loc_model_matrix, 1, GL_FALSE, glm::value_ptr(modelMatrix));
    mesh->Render();
}

void Tema2::FrameStart() {
    if (isGameOver) {
        // fundal rosu
        glClearColor(0.8f, 0, 0, 1);
    }
    else {
        // cer albastru
        glClearColor(0.5f, 0.7f, 1.0f, 1.0f);
    }
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}
void Tema2::FrameEnd() { //DrawCoordinateSystem(); }
}
#pragma once

#include <vector>
#include <string>
#include "components/simple_scene.h"
#include "components/transform.h"
#include "components/text_renderer.h"

namespace m1
{
    struct Rail {
        glm::vec3 startPos;
        glm::vec3 endPos;
        int type;
        bool isDamaged;
        float damageTimer;
    };

    struct Station {
        glm::vec3 position;
        std::string meshName;
        glm::vec3 scale;
    };

    class Tema2 : public gfxc::SimpleScene
    {
    public:
        Tema2();
        ~Tema2();
        void Init() override;
        void OnKeyPress(int key, int mods) override;

    private:
        void FrameStart() override;
        void Update(float deltaTimeSeconds) override;
        void FrameEnd() override;
        void OnInputUpdate(float deltaTime, int mods) override;

        void RenderMesh(Mesh* mesh, Shader* shader, const glm::mat4& modelMatrix);

        void DrawTerrain();
        void DrawRails();
        void RenderLocomotive(const glm::mat4& baseMatrix);
        void RenderWagon(const glm::mat4& baseMatrix);
        void DrawStations();
        std::vector<Station> stations;

        Mesh* CreateBox(const std::string& name, glm::vec3 color);
        Mesh* CreateSphere(const std::string& name, glm::vec3 color, int sectors = 20, int stacks = 20);

    protected:
        glm::vec3 trainPos;
        float trainProgress;
        float trainSpeed;
        int currentRailIndex;
        std::vector<Rail> railRoad;

        // drezina
        glm::vec3 drezinaPos;
        float drezinaProgress;
        int drezinaRailIndex;
        float handleAnimation; // pentru miscarea manetei
        float elapsedTime = 0.0f;

		// segment stricat
        float damageSpawnTimer = 0.0f;

        // camera
        float cameraDistance = 5.0f;
        float cameraHeight = 3.0f;
        void RenderDrezina(const glm::mat4& baseMatrix);

        int targetStationIndex; // indexul garii spre care merge trenul
        bool isWaitingAtStation; // trenul stationeaza?
        float stationWaitTimer; // timer

		// stare joc
        bool isGameOver;
        gfxc::TextRenderer* textRenderer;

        glm::vec3 colorField = glm::vec3(0.46f, 0.73f, 0.34f);
        glm::vec3 colorWater = glm::vec3(0.3f, 0.75f, 0.9f);
        glm::vec3 colorMountain = glm::vec3(0.58f, 0.44f, 0.35f);
        glm::vec3 colorLocoGreen = glm::vec3(0.0f, 1.0f, 0.0f);
        glm::vec3 colorLocoBlue = glm::vec3(0.0f, 0.0f, 1.0f);
        glm::vec3 colorRed = glm::vec3(1.0f, 0.0f, 0.0f);
        glm::vec3 colorYellow = glm::vec3(1.0f, 1.0f, 0.0f);
        glm::vec3 colorStationBlue = glm::vec3(0.2f, 0.3f, 0.8f);
        glm::vec3 colorStationOrange = glm::vec3(0.9f, 0.5f, 0.2f);
        glm::vec3 colorStationGrey = glm::vec3(0.6f, 0.6f, 0.6f);
    };
}
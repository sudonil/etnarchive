#pragma once
#include "memory.h"
#include "offsets.h"
#include "vector_math.h"
#include <vector>
#include <iostream>

class Instance {
protected:
    uintptr_t address;

public:
    Instance() : address(0) {} Instance(uintptr_t addr) : address(addr) {}
    uintptr_t GetAddress() const { return address; }
    bool IsValid() const { return address != 0; }

    std::string GetName() const {
        if (!IsValid()) return "";
        uintptr_t name_ptr = mem.Read<uintptr_t>(address + Offsets::Instance::Name);
        return mem.ReadString(name_ptr);
    }

    std::string GetClassName() const {
        if (!IsValid()) return "";
        uintptr_t desc = mem.Read<uintptr_t>(address + Offsets::Instance::ClassDescriptor);
        if (!desc) return "";
        uintptr_t name_ptr = mem.Read<uintptr_t>(desc + Offsets::Instance::ClassName);
        return mem.ReadString(name_ptr);
    }

    std::vector<Instance> GetChildren() const {
        std::vector<Instance> children;
        if (!IsValid()) return children;

        uintptr_t children_struct = mem.Read<uintptr_t>(address + Offsets::Instance::ChildrenStart);
        if (!children_struct) return children;

        uintptr_t start = mem.Read<uintptr_t>(children_struct);
        uintptr_t end = mem.Read<uintptr_t>(children_struct + Offsets::Instance::ChildrenEnd);

        if (!start || !end || start >= end) return children;

        // Safety limit to avoid infinite loops on corrupted memory
        size_t count = 0;
        for (uintptr_t ptr = start; ptr < end && count < 10000; ptr += 16, count++) {
            uintptr_t child = mem.Read<uintptr_t>(ptr);
            if (child != 0 && child != 0xFFFFFFFFFFFFFFFF) {
                children.emplace_back(child);
            }
        }
        return children;
    }

    Instance FindFirstChild(const std::string& name) const {
        for (auto child : GetChildren()) {
            if (child.GetName() == name) return child;
        }
        return Instance(0);
    }
};

class BasePart : public Instance {
public:
    BasePart(uintptr_t addr = 0) : Instance(addr) {}

    Vector3 GetPosition() const {
        if (!IsValid()) return Vector3();
        uintptr_t primitive = mem.Read<uintptr_t>(address + Offsets::BasePart::Primitive);
        if (!primitive) return Vector3();
        return mem.Read<Vector3>(primitive + Offsets::Primitive::Position);
    }

    Vector3 GetSize() const {
        if (!IsValid()) return Vector3();
        uintptr_t primitive = mem.Read<uintptr_t>(address + Offsets::BasePart::Primitive);
        if (!primitive) return Vector3();
        return mem.Read<Vector3>(primitive + Offsets::Primitive::Size);
    }
};

class Humanoid : public Instance {
public:
    Humanoid(uintptr_t addr = 0) : Instance(addr) {}

    float GetHealth() const {
        if (!IsValid()) return 0.0f;
        return mem.Read<float>(address + Offsets::Humanoid::Health);
    }

    float GetMaxHealth() const {
        if (!IsValid()) return 100.0f;
        return mem.Read<float>(address + Offsets::Humanoid::MaxHealth);
    }
};

class Model : public Instance {
public:
    Model(uintptr_t addr = 0) : Instance(addr) {}

    BasePart GetRootPart() const {
        if (!IsValid()) return BasePart(0);

        // Method 1: Model::PrimaryPart direct offset
        uintptr_t pp = mem.Read<uintptr_t>(address + Offsets::Model::PrimaryPart);
        if (pp) return BasePart(pp);

        // Method 2: Find Humanoid first, then use Humanoid::HumanoidRootPart offset
        Humanoid hum = GetHumanoid();
        if (hum.IsValid()) {
            uintptr_t hrp = mem.Read<uintptr_t>(hum.GetAddress() + Offsets::Humanoid::HumanoidRootPart);
            if (hrp) return BasePart(hrp);
        }

        // Method 3: Fallback to name search
        return BasePart(FindFirstChild("HumanoidRootPart").GetAddress());
    }

    BasePart GetHead() const {
        if (!IsValid()) return BasePart(0);
        // Head doesn't have a direct offset, use name search
        return BasePart(FindFirstChild("Head").GetAddress());
    }

    Humanoid GetHumanoid() const {
        if (!IsValid()) return Humanoid(0);
        // Try name first
        Instance h = FindFirstChild("Humanoid");
        if (h.IsValid()) return Humanoid(h.GetAddress());
        // Fallback: search by className
        for (auto& child : GetChildren()) {
            if (child.GetClassName() == "Humanoid") return Humanoid(child.GetAddress());
        }
        return Humanoid(0);
    }
};

class Player : public Instance {
public:
    Player(uintptr_t addr = 0) : Instance(addr) {}

    Model GetCharacter() const {
        if (!IsValid()) return Model(0);
        return Model(mem.Read<uintptr_t>(address + Offsets::Player::ModelInstance));
    }

    int GetTeamId() const {
        if (!IsValid()) return -1;
        uintptr_t team = mem.Read<uintptr_t>(address + Offsets::Player::Team);
        if (!team) return -1;
        return mem.Read<int>(team + Offsets::Team::BrickColor); // Simple way to differentiate teams
    }
};

class Workspace : public Instance {
public:
    Workspace(uintptr_t addr = 0) : Instance(addr) {}

    Instance GetCurrentCamera() const {
        if (!IsValid()) return Instance(0);
        return Instance(mem.Read<uintptr_t>(address + Offsets::Workspace::CurrentCamera));
    }
};

class VisualEngine {
private:
    uintptr_t address;

public:
    VisualEngine(uintptr_t addr = 0) : address(addr) {}

    bool IsValid() const { return address != 0; }

    Vector2 GetDimensions() const {
        if (!IsValid()) return Vector2();
        return mem.Read<Vector2>(address + Offsets::VisualEngine::Dimensions);
    }

    Matrix4 GetViewMatrix() const {
        if (!IsValid()) return Matrix4{};
        return mem.Read<Matrix4>(address + Offsets::VisualEngine::ViewMatrix);
    }
};

namespace SDK {
    inline VisualEngine visualEngine;
    inline Workspace workspace;
    inline Instance playersService;
    inline Player localPlayer;

    inline bool Init() {
        // === VisualEngine: base + Pointer gives VE address DIRECTLY ===
        // (NOT a RenderView — the skill docs say "VisualEngine::Pointer → view matrix, screen dims")
        uintptr_t veAddr = mem.Read<uintptr_t>(mem.GetBase() + Offsets::VisualEngine::Pointer);
        std::cout << "  VisualEngine (direct): 0x" << std::hex << veAddr << std::dec << "\n";
        if (!veAddr) { std::cout << "  [-] VisualEngine is null!\n"; return false; }
        visualEngine = VisualEngine(veAddr);

        // Sanity check: read screen dimensions immediately
        {
            Vector2 dims = visualEngine.GetDimensions();
            std::cout << "  Screen dims: " << dims.x << " x " << dims.y << "\n";
            if (dims.x < 1.0f || dims.y < 1.0f) {
                std::cout << "  [!] Dims are zero — VE pointer may need double-deref\n";
                // Try double dereference: base+Pointer → ptr → VE
                uintptr_t veAddr2 = mem.Read<uintptr_t>(veAddr);
                if (veAddr2) {
                    visualEngine = VisualEngine(veAddr2);
                    dims = visualEngine.GetDimensions();
                    std::cout << "  VisualEngine (double-deref): 0x" << std::hex << veAddr2 << std::dec << "\n";
                    std::cout << "  Screen dims (retry): " << dims.x << " x " << dims.y << "\n";
                    if (dims.x < 1.0f) {
                        // Try through RenderView: ptr → RenderView, RV+0x10 → VE
                        uintptr_t veAddr3 = mem.Read<uintptr_t>(veAddr2 + Offsets::RenderView::VisualEngine);
                        if (veAddr3 > 0x10000) {
                            visualEngine = VisualEngine(veAddr3);
                            dims = visualEngine.GetDimensions();
                            std::cout << "  VisualEngine (RV path): 0x" << std::hex << veAddr3 << std::dec << "\n";
                            std::cout << "  Screen dims (RV retry): " << dims.x << " x " << dims.y << "\n";
                        }
                    }
                }
            }
        }

        // === DataModel: try BOTH paths ===
        uintptr_t dataModel = 0;

        // Path A: Static FakeDataModel::Pointer from base
        uintptr_t fakeDataModel = mem.Read<uintptr_t>(mem.GetBase() + Offsets::FakeDataModel::Pointer);
        std::cout << "  FakeDataModel (static): 0x" << std::hex << fakeDataModel << std::dec << "\n";
        if (fakeDataModel) {
            dataModel = mem.Read<uintptr_t>(fakeDataModel + Offsets::FakeDataModel::RealDataModel);
            std::cout << "  DataModel (from static FDM): 0x" << std::hex << dataModel << std::dec << "\n";
        }

        // Path B: Through VisualEngine + FakeDataModel offset
        if (!dataModel || dataModel < 0x10000) {
            uintptr_t fdmViaVE = mem.Read<uintptr_t>(veAddr + Offsets::VisualEngine::FakeDataModel);
            std::cout << "  FakeDataModel (via VE): 0x" << std::hex << fdmViaVE << std::dec << "\n";
            if (fdmViaVE) {
                uintptr_t dm2 = mem.Read<uintptr_t>(fdmViaVE + Offsets::FakeDataModel::RealDataModel);
                std::cout << "  DataModel (from VE path): 0x" << std::hex << dm2 << std::dec << "\n";
                if (dm2 > 0x10000) dataModel = dm2;
            }
        }

        if (!dataModel) { std::cout << "  [-] DataModel is null from all paths!\n"; return false; }

        Instance root(dataModel);

        // Debug: dump DataModel children to see what's there
        {
            uintptr_t childStruct = mem.Read<uintptr_t>(dataModel + Offsets::Instance::ChildrenStart);
            std::cout << "  DM children_struct: 0x" << std::hex << childStruct << std::dec << "\n";
            if (childStruct) {
                uintptr_t start = mem.Read<uintptr_t>(childStruct);
                uintptr_t end = mem.Read<uintptr_t>(childStruct + Offsets::Instance::ChildrenEnd);
                std::cout << "  DM children start: 0x" << std::hex << start << " end: 0x" << end << std::dec << "\n";
                if (start && end && start < end) {
                    size_t childCount = (end - start) / 16;
                    std::cout << "  DM child count: " << childCount << "\n";
                    size_t printed = 0;
                    for (uintptr_t ptr = start; ptr < end && printed < 15; ptr += 16, printed++) {
                        uintptr_t child = mem.Read<uintptr_t>(ptr);
                        if (child && child != 0xFFFFFFFFFFFFFFFF) {
                            Instance inst(child);
                            std::string name = inst.GetName();
                            std::string cls = inst.GetClassName();
                            std::cout << "    [" << printed << "] 0x" << std::hex << child << std::dec
                                      << " cls=\"" << cls << "\" name=\"" << name << "\"\n";
                        }
                    }
                } else {
                    std::cout << "  [!] DataModel children range invalid\n";
                }
            } else {
                std::cout << "  [!] DataModel children_struct is null\n";
            }
        }

        // Try FindFirstChild for services
        workspace = Workspace(root.FindFirstChild("Workspace").GetAddress());
        playersService = root.FindFirstChild("Players");

        // Fallback: use DataModel::Workspace direct offset if FindFirstChild failed
        if (!workspace.IsValid()) {
            uintptr_t wsAddr = mem.Read<uintptr_t>(dataModel + Offsets::DataModel::Workspace);
            std::cout << "  Workspace (direct offset 0x178): 0x" << std::hex << wsAddr << std::dec << "\n";
            if (wsAddr) workspace = Workspace(wsAddr);
        }

        std::cout << "  Workspace final: 0x" << std::hex << workspace.GetAddress() << std::dec << "\n";
        std::cout << "  Players final: 0x" << std::hex << playersService.GetAddress() << std::dec << "\n";

        if (playersService.IsValid()) {
            localPlayer = Player(mem.Read<uintptr_t>(playersService.GetAddress() + Offsets::Player::LocalPlayer));
            std::cout << "  LocalPlayer: 0x" << std::hex << localPlayer.GetAddress() << std::dec << "\n";

            Model localChar = localPlayer.GetCharacter();
            std::cout << "  LocalPlayer Character: 0x" << std::hex << localChar.GetAddress() << std::dec << "\n";
            if (localChar.IsValid()) {
                BasePart rootPart = localChar.GetRootPart();
                std::cout << "  LocalPlayer RootPart: 0x" << std::hex << rootPart.GetAddress() << std::dec << "\n";
                if (rootPart.IsValid()) {
                    Vector3 pos = rootPart.GetPosition();
                    std::cout << "  Position: (" << pos.x << ", " << pos.y << ", " << pos.z << ")\n";
                }
            }

            auto pchildren = playersService.GetChildren();
            std::cout << "  Players service has " << pchildren.size() << " children\n";
            for (size_t i = 0; i < pchildren.size() && i < 5; i++) {
                std::cout << "    [" << i << "] \"" << pchildren[i].GetName() << "\"\n";
            }
        }

        return workspace.IsValid() || playersService.IsValid();
    }

    inline bool WorldToScreen(const Vector3& world, Vector2& screen) {
        if (!visualEngine.IsValid()) return false;

        Matrix4 view = visualEngine.GetViewMatrix();
        Vector2 dims = visualEngine.GetDimensions();

        if (dims.x < 1.0f || dims.y < 1.0f) return false;

        Vector4 clip = view.Multiply({ world.x, world.y, world.z, 1.0f });
        if (clip.w < 0.1f) return false;

        clip.x /= clip.w;
        clip.y /= clip.w;

        screen.x = (dims.x / 2.0f * clip.x) + (dims.x / 2.0f);
        screen.y = -(dims.y / 2.0f * clip.y) + (dims.y / 2.0f);

        return true;
    }
}

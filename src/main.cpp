#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

// Tạo file cấu hình cho mod
$on_mod(Loaded) {
    log::info("Mod Xoay Icon da load!");
}

// Hook vào màn hình chơi game (PlayLayer)
class $modify(MyPlayLayer, PlayLayer) {
    void update(float dt) {
        PlayLayer::update(dt);

        // Lấy tất cả các node con (bao gồm icon, đồng xu, thanh máu...)
        auto children = this->getChildren();
        if (!children) return;

        for (unsigned int i = 0; i < children->count(); ++i) {
            auto node = typeinfo_cast<CCNode*>(children->objectAtIndex(i));
            if (!node) continue;

            // Kiểm tra xem có phải là Icon của người chơi không
            // (Thường icon player là PlayerObject hoặc có chữ "Player" trong tên)
            std::string name = node->getID();
            if (name.find("Player") != std::string::npos || name == "icon") {
                // Code xoay: tăng góc xoay mỗi frame
                float currentAngle = node->getRotation();
                node->setRotation(currentAngle + 2.0f); // 2.0f là tốc độ xoay, chỉnh số này để xoay nhanh chậm
            }
        }
    }
};

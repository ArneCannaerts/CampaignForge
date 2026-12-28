#ifndef INVENTORY_ENUMS_H
#define INVENTORY_ENUMS_H

#include <string>

namespace cforge
{

enum class EquipmentCategory
{
    TOOL,
    TOOLKIT,
    LIGHT_SOURCE,
    CONTAINER,
    CLOTHING,
    ACCESSORY,
    MUSICAL_INSTRUMENT,
    CAMPING_GEAR,
    OTHER
};

enum class EquipmentSlot
{
    HEAD,
    CHEST,
    HANDS,
    FEET,
    BACK,
    BELT,
    ACCESSORY,
    NONE
};

enum class ArmorSlot
{
    HEAD,
    CHEST,
    LEGS,
    HANDS,
    FEET,
    SHIELD
};

enum class ArmorCategory
{
    LIGHT,
    MEDIUM,
    HEAVY,
    SHIELD
};

inline std::string ToString(EquipmentCategory value)
{
    switch (value)
    {
    case EquipmentCategory::TOOL: return "Tool";
    case EquipmentCategory::TOOLKIT: return "Toolkit";
    case EquipmentCategory::LIGHT_SOURCE: return "Light source";
    case EquipmentCategory::CONTAINER: return "Container";
    case EquipmentCategory::CLOTHING: return "Clothing";
    case EquipmentCategory::ACCESSORY: return "Accessory";
    case EquipmentCategory::MUSICAL_INSTRUMENT: return "Musical instrument";
    case EquipmentCategory::CAMPING_GEAR: return "Camping gear";
    case EquipmentCategory::OTHER: return "Other";
    }
    return "Unknown";
}

inline std::string ToString(EquipmentSlot value)
{
    switch (value)
    {
    case EquipmentSlot::HEAD: return "Head";
    case EquipmentSlot::CHEST: return "Chest";
    case EquipmentSlot::HANDS: return "Hands";
    case EquipmentSlot::FEET: return "Feet";
    case EquipmentSlot::BACK: return "Back";
    case EquipmentSlot::BELT: return "Belt";
    case EquipmentSlot::ACCESSORY: return "Accessory";
    case EquipmentSlot::NONE: return "None";
    }
    return "Unknown";
}

inline std::string ToString(ArmorSlot value)
{
    switch (value)
    {
    case ArmorSlot::HEAD: return "Head";
    case ArmorSlot::CHEST: return "Chest";
    case ArmorSlot::LEGS: return "Legs";
    case ArmorSlot::HANDS: return "Hands";
    case ArmorSlot::FEET: return "Feet";
    case ArmorSlot::SHIELD: return "Shield";
    }
    return "Unknown";
}

inline std::string ToString(ArmorCategory value)
{
    switch (value)
    {
    case ArmorCategory::LIGHT: return "Light";
    case ArmorCategory::MEDIUM: return "Medium";
    case ArmorCategory::HEAVY: return "Heavy";
    case ArmorCategory::SHIELD: return "Shield";
    }
    return "Unknown";
}

} // namespace cforge

#endif // INVENTORY_ENUMS_H

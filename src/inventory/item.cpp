#include "item.h"
#include <stdexcept>

Item::Item(ItemID id)
    : id{id}
{
}

void Item::UseItem()
{
}

void Item::SetName(std::string n)
{
    name = n;
}

std::string Item::GetName() const
{
    return name;
}

void Item::SetDesc(std::string d)
{
    description = d;
}

std::string Item::GetDesc() const
{
    return description;
}

void Item::SetWeight(float w)
{
    if (w < 0.0f)
        throw std::invalid_argument("Weight can't be negative");

    weight = w;
}

float Item::GetWeight() const
{
    return weight;
}

void Item::SetValue(float v)
{
    if (v < 0.0f)
        throw std::invalid_argument("Value can't be negative");

    value = v;
}

float Item::GetValue() const
{
    return value;
}

ItemID Item::GetID() const
{
    return id;
}
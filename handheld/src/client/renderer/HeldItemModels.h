#pragma once

class ItemInstance;

// The model of a held item is made once and kept under a number
namespace HeldItemModels {
constexpr int Count = 512;

/// Variants that look different have models of their own, under numbers that no tile has
int numberOf(const ItemInstance& item);
} // namespace HeldItemModels

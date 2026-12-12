#pragma once

class Recipe;

// Where the player crafts. Each place has recipes of its own.
enum class CraftingPlace { Hands, Workbench, Stonecutter };

bool hasRecipe(CraftingPlace place, Recipe& recipe);

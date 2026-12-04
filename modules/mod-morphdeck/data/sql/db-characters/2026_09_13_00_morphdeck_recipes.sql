-- MorphDeck Phase 5 v0 — crafted spells (forge recipes) per character.
-- Mirrors morphdeck_forge.h: one row per crafted recipe; fragment_cost and
-- version are recorded at craft time so Unmake refunds what was actually
-- paid even if the recipe table changes later.
CREATE TABLE IF NOT EXISTS `character_morphdeck_recipes` (
  `guid` INT UNSIGNED NOT NULL,
  `recipe_id` INT UNSIGNED NOT NULL,
  `spell_id` INT UNSIGNED NOT NULL,
  `fragment_id` INT UNSIGNED NOT NULL,
  `fragment_cost` INT UNSIGNED NOT NULL DEFAULT 1,
  `version` INT UNSIGNED NOT NULL DEFAULT 1,
  `crafted_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`guid`, `recipe_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

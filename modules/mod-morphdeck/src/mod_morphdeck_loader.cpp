/*
 * MorphDeck AzerothCore module.
 * Registers the initial MorphDeck adaptation scripts.
 */

void AddMorphdeckPlayerScripts();
void AddMorphdeckCommandScripts();

// AzerothCore module loader naming convention: folder dashes become underscores.
void Addmod_morphdeckScripts()
{
    AddMorphdeckPlayerScripts();
    AddMorphdeckCommandScripts();
}

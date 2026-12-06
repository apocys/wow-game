/*
 * MorphDeck AzerothCore module.
 * Registers the MorphDeck scripts.
 */

void AddMorphdeckPlayerScripts();
void AddMorphdeckCommandScripts();
void AddMorphdeckWardenScripts();

// AzerothCore module loader naming convention: folder dashes become underscores.
void Addmod_morphdeckScripts()
{
    AddMorphdeckPlayerScripts();
    AddMorphdeckCommandScripts();
    AddMorphdeckWardenScripts();
}

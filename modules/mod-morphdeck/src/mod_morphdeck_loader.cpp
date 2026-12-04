/*
 * MorphDeck AzerothCore module.
 * Registers the initial MorphDeck adaptation scripts.
 */

void AddMorphdeckPlayerScripts();
void AddMorphdeckCommandScripts();
void AddMorphdeckMoteScripts();
void AddMorphdeckNurseryScripts();
void AddMorphdeckCreatureScripts();
void AddMorphdeckAct1Scripts();
void AddStormbreakPhaseAScripts();
void AddMorphdeckForgeScripts();
void AddMorphdeckLarderScripts();

// AzerothCore module loader naming convention: folder dashes become underscores.
void Addmod_morphdeckScripts()
{
    AddMorphdeckPlayerScripts();
    AddMorphdeckCommandScripts();
    AddMorphdeckMoteScripts();
    AddMorphdeckNurseryScripts();
    AddMorphdeckCreatureScripts();
    AddMorphdeckAct1Scripts();
    AddStormbreakPhaseAScripts();
    AddMorphdeckForgeScripts();
    AddMorphdeckLarderScripts();
}

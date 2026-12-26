#pragma once
#include <string>
#include <vector>

// Petits utilitaires de fichiers, partagés par les niveaux, les décors, l'éditeur...
namespace FileUtil
{
    // Écrit `content` dans `path` sans jamais laisser un fichier à moitié écrit :
    //  1. écriture dans "<path>.tmp"
    //  2. si `path` existe déjà et que keepBackup est vrai, il est copié en "<path>.bak"
    //  3. le fichier temporaire remplace `path`
    // Les dossiers manquants sont créés. Renvoie false si une étape échoue (l'ancien fichier reste alors intact).
    bool writeAtomic(const std::string& path, const std::string& content, bool keepBackup = true);

    bool exists(const std::string& path);
    bool copyFile(const std::string& from, const std::string& to);      // écrase la destination

    // Noms (sans extension, triés) des fichiers d'un dossier dont l'extension est dans la liste (ex. {".tmj"}).
    // Dossier absent : liste vide.
    std::vector<std::string> listStems(const std::string& folder, const std::vector<std::string>& extensions);
}

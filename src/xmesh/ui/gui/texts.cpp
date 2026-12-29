/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 23/12/2026 by @author Tsukini

File Name:
##  @file texts.cpp

File Description:
##  Words of the graphical interface
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xmesh/ui/gui/texts.hpp"
#include <array>

struct Entry {
    const char* key;
    const char* en;
    const char* fr;
};

static constexpr std::array TEXTS = {
    Entry{"app.projects", "Projects", "Projets"},
    Entry{"app.pick", "Choose or create a project", "Choisissez ou créez un projet"},
    Entry{"app.search", "Search", "Rechercher"},
    Entry{"view.first", "Press New project (Ctrl+N), or drop photos, a video or a capture file here",
        "Appuyez sur Nouveau projet (Ctrl+N), ou déposez ici des photos, une vidéo ou un fichier de capture"},
    Entry{"view.pick", "Choose a project on the left, or drop photos here",
        "Choisissez un projet à gauche, ou déposez des photos ici"},
    Entry{"view.photos", "Drop photos or a video here, or import them on the right",
        "Déposez ici des photos ou une vidéo, ou importez-les à droite"},
    Entry{"view.build", "Press Build the model to see it here", "Appuyez sur Construire le modèle pour le voir ici"},
    Entry{"view.controls", "Drag: turn - Shift+drag: move - Wheel: zoom - F: frame",
        "Glisser : tourner - Maj+glisser : déplacer - Molette : zoom - F : cadrer"},
    Entry{"view.unsupported", "This computer cannot draw the 3D view (OpenGL 3.3 is missing). Export the model to open it elsewhere.",
        "Cet ordinateur ne peut pas afficher la vue 3D (OpenGL 3.3 absent). Exportez le modèle pour l'ouvrir ailleurs."},
    Entry{"facts.warning", "Warning", "Attention"},
    Entry{"project.new", "New project", "Nouveau projet"},
    Entry{"project.name", "Name (letters, digits, - _ .)", "Nom (lettres, chiffres, - _ .)"},
    Entry{"project.mode", "What is scanned", "Ce qui est scanné"},
    Entry{"project.delete", "Delete project", "Supprimer le projet"},
    Entry{"project.delete.ask", "Delete {name} with its photos and model? It cannot be undone.",
        "Supprimer {name} avec ses photos et son modèle ? C'est définitif."},
    Entry{"mode.object", "Object (walk around it)", "Objet (tourner autour)"},
    Entry{"mode.place", "Place (walk through it)", "Lieu (le parcourir)"},
    Entry{"mode.import", "Imported photos or video", "Photos ou vidéo importées"},
    Entry{"mode.turntable", "Turntable (fixed camera)", "Plateau tournant (caméra fixe)"},

    Entry{"capture.title", "Photos and model", "Photos et modèle"},
    Entry{"capture.import", "Import photos or video", "Importer photos ou vidéo"},
    Entry{"capture.files", "Photos and videos", "Photos et vidéos"},
    Entry{"capture.record", "Record from a camera", "Enregistrer avec une caméra"},
    Entry{"capture.camera", "Camera", "Caméra"},
    Entry{"capture.count", "Photos to take (one per second)", "Photos à prendre (une par seconde)"},
    Entry{"capture.nocamera", "No camera found", "Aucune caméra trouvée"},
    Entry{"capture.recording", "REC - the camera is recording", "REC - la caméra enregistre"},
    Entry{"capture.added", "{n} photos added", "{n} photos ajoutées"},
    Entry{"capture.skipped", "{n} files skipped", "{n} fichiers ignorés"},
    Entry{"build.start", "Build the model", "Construire le modèle"},
    Entry{"build.again", "A model exists. Build it again?", "Un modèle existe. Le reconstruire ?"},
    Entry{"build.done", "Model built", "Modèle construit"},
    Entry{"splats.train", "Train splats", "Entraîner les splats"},
    Entry{"splats.show", "Show splat points", "Voir les points des splats"},
    Entry{"splats.done", "Splats trained", "Splats entraînés"},
    Entry{"facts.splats", "Splats trained", "Splats entraînés"},
    Entry{"job.busy", "Another task is running", "Une autre tâche est en cours"},
    Entry{"job.cancel", "Cancel", "Annuler"},
    Entry{"job.cancelled", "Cancelled", "Annulé"},
    Entry{"job.close", "A job is running. Cancel it and close?", "Une tâche est en cours. L'annuler et fermer ?"},

    Entry{"facts.photos", "{n} photos", "{n} photos"},
    Entry{"facts.nomodel", "No model yet", "Pas encore de modèle"},
    Entry{"facts.model", "{v} vertices, {t} triangles", "{v} sommets, {t} triangles"},
    Entry{"facts.unscaled", "Unscaled: give a real distance", "Sans échelle : donnez une distance réelle"},
    Entry{"facts.residual", "{n} measures, worst gap {mm} mm", "{n} mesures, écart maximal {mm} mm"},
    Entry{"source.distance", "measured distance", "distance mesurée"},
    Entry{"source.reference", "reference object", "objet de référence"},
    Entry{"source.marker", "printed marker", "marqueur imprimé"},
    Entry{"source.poses", "phone positions", "positions du téléphone"},

    Entry{"scale.title", "Scale", "Échelle"},
    Entry{"scale.distance", "Distance", "Distance"},
    Entry{"scale.reference", "Object", "Objet"},
    Entry{"scale.marker", "Marker", "Marqueur"},
    Entry{"scale.distance.hint", "Click two points of the model, then give their real distance",
        "Cliquez deux points du modèle, puis donnez leur distance réelle"},
    Entry{"scale.reference.hint", "Click the 4 corners of the object, going around it, where the two edges would meet",
        "Cliquez les 4 coins de l'objet, en faisant le tour, là où les deux bords se rejoindraient"},
    Entry{"scale.marker.hint", "Print the marker, put it in the scene, and give the side of its black square",
        "Imprimez le marqueur, posez-le dans la scène et donnez le côté de son carré noir"},
    Entry{"scale.marker.missing", "This build cannot read markers (no OpenCV)", "Cette version ne lit pas les marqueurs (sans OpenCV)"},
    Entry{"scale.card", "Bank card", "Carte bancaire"},
    Entry{"scale.points", "{n} points", "{n} points"},
    Entry{"scale.apply", "Apply scale", "Appliquer l'échelle"},
    Entry{"scale.clear", "Clear points", "Effacer les points"},
    Entry{"scale.save", "Save marker sheet", "Enregistrer le marqueur"},
    Entry{"scale.saved", "Print it at 100 %, then check the side or the 150 mm bar with a ruler",
        "Imprimez à 100 %, puis vérifiez à la règle le côté ou la barre de 150 mm"},
    Entry{"scale.done", "Scale applied", "Échelle appliquée"},

    Entry{"measure.title", "Measure", "Mesurer"},
    Entry{"measure.hint", "Click points in order around a surface: length, perimeter, area. One more above it: height and volume. "
        "Not a surveying tool: check what matters with a tape",
        "Cliquez des points en faisant le tour d'une surface : longueur, périmètre, aire. Un de plus au-dessus : hauteur et volume. "
        "Ce n'est pas un instrument de métrologie : vérifiez au mètre ce qui compte"},
    Entry{"measure.start", "Measure points", "Mesurer des points"},
    Entry{"measure.height.pick", "Next point is the height", "Le prochain point est la hauteur"},
    Entry{"measure.undo", "Remove the last point", "Retirer le dernier point"},
    Entry{"measure.whole", "Whole model", "Modèle entier"},
    Entry{"measure.open", "Open model: no volume (\"Solid for printing\" closes it)", "Modèle ouvert : pas de volume (« Solide imprimable » le ferme)"},
    Entry{"figure.length", "Length", "Longueur"},
    Entry{"figure.perimeter", "Perimeter", "Périmètre"},
    Entry{"figure.area", "Area", "Aire"},
    Entry{"figure.height", "Height", "Hauteur"},
    Entry{"figure.volume", "Volume", "Volume"},
    Entry{"figure.surface", "Surface of the model", "Surface du modèle"},

    Entry{"capture.background", "Photo without the object", "Photo sans l'objet"},
    Entry{"capture.background.done", "Object cut out of the photos", "Objet détouré sur les photos"},
    Entry{"masks.missing", "Turntable: this build cannot cut the object out of the photos (no OpenCV)",
        "Plateau tournant : cette version ne détoure pas l'objet sur les photos (sans OpenCV)"},
    Entry{"facts.edited", "Edited", "Modifié"},

    Entry{"edit.title", "Clean up", "Nettoyage"},
    Entry{"edit.crop", "Keep the box of the picked points", "Garder la boîte des points choisis"},
    Entry{"edit.floor", "Remove the floor", "Retirer le sol"},
    Entry{"edit.pieces", "Remove small loose pieces", "Retirer les petits morceaux isolés"},
    Entry{"edit.holes", "Close the holes", "Boucher les trous"},
    Entry{"edit.smooth", "Smooth", "Lisser"},
    Entry{"edit.solid", "Solid for printing (no texture)", "Solide imprimable (sans texture)"},
    Entry{"edit.faces", "Most triangles", "Triangles au plus"},
    Entry{"edit.faces.all", "All", "Tous"},
    Entry{"edit.clean", "Clean up", "Nettoyer"},
    Entry{"edit.need", "Choose a step (the box needs 2 picked points)", "Choisissez une étape (la boîte demande 2 points)"},
    Entry{"edit.done", "Model cleaned", "Modèle nettoyé"},
    Entry{"edit.revert", "Back to the built model", "Revenir au modèle construit"},
    Entry{"edit.merge", "Merge a second pass", "Fusionner une deuxième passe"},
    Entry{"edit.merge.pick", "Project to add to this one", "Projet à ajouter à celui-ci"},
    Entry{"pick.none", "No other project has a model", "Aucun autre projet n'a de modèle"},
    Entry{"edit.merge.done", "Passes merged", "Passes fusionnées"},

    Entry{"value.auto", "Automatic", "Automatique"},
    Entry{"plan.title", "Floor plan and comparison", "Plan au sol et comparaison"},
    Entry{"plan.cut", "Cut above the floor", "Coupe au-dessus du sol"},
    Entry{"plan.export", "Export the floor plan", "Exporter le plan au sol"},
    Entry{"plan.done", "Floor plan written", "Plan au sol écrit"},
    Entry{"compare.tolerance", "Tolerance", "Tolérance"},
    Entry{"compare.start", "Compare with another scan", "Comparer avec un autre scan"},
    Entry{"compare.pick", "Second scan of the same place", "Second scan du même endroit"},
    Entry{"compare.done", "Scans compared", "Scans comparés"},
    Entry{"compare.model", "Model", "Modèle"},
    Entry{"compare.changed", "New or moved", "Nouveau ou déplacé"},
    Entry{"compare.missing", "Gone or unseen", "Disparu ou non vu"},
    Entry{"compare.fit", "Alignment gap {gap}, {n}% seen by both, tolerance {tolerance}",
        "Écart d'alignement {gap}, {n} % vus par les deux, tolérance {tolerance}"},
    Entry{"compare.figures", "{side}: {n}% within tolerance, median {median}, 95% under {high}, largest {largest}",
        "{side} : {n} % dans la tolérance, médiane {median}, 95 % sous {high}, plus grand écart {largest}"},

    Entry{"export.title", "Export", "Export"},
    Entry{"export.unit", "Unit", "Unité"},
    Entry{"export.auto", "Of the format", "Du format"},
    Entry{"export.button", "Export the model", "Exporter le modèle"},
    Entry{"export.replace", "Files of this name exist. Replace them?", "Des fichiers de ce nom existent. Les remplacer ?"},
    Entry{"export.done", "{n} files written", "{n} fichiers écrits"},
};

_cold void xmesh::ui::add_texts(x::design::Texts& texts)
{
    for (const Entry& entry: TEXTS)
        texts.add(entry.key, entry.en, entry.fr);
}

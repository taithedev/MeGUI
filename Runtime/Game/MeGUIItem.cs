#nullable enable
using UnityEngine;

namespace MeGUI
{
    /// <summary>A thing players can have, for <see cref="MeGUIInventory"/>.</summary>
    [CreateAssetMenu(menuName = "MeGUI/Item", fileName = "New Item", order = 94)]
    public sealed class MeGUIItem : ScriptableObject
    {
        [Tooltip("Empty: the name of the file.")] public string title = "";
        [TextArea] public string about = "";
        [MeGUIName(MeGUIList.Icons)] public string icon = "box";
        [Tooltip("How many fit into one place."), Min(1)] public int stack = 20;
        [Tooltip("What the button says. Empty: it cannot be used.")] public string use = "Use";
        [Tooltip("Is one gone after it was used?")] public bool usedUp = true;
        public string Title => title.Length > 0 ? title : name;
    }
}

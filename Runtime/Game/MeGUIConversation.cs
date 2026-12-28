#nullable enable
using System;
using System.Collections.Generic;
using UnityEngine;

namespace MeGUI
{
    /// <summary>What somebody says, with answers to choose from. Shown by <see cref="MeGUIDialogue"/>.</summary>
    [CreateAssetMenu(menuName = "MeGUI/Conversation", fileName = "New Conversation", order = 95)]
    public sealed class MeGUIConversation : ScriptableObject
    {
        [Serializable] public sealed class Answer
        {
            public string text = "";
            [Tooltip("The name of the line that follows. Empty: the end.")] public string next = "";
        }
        [Serializable] public sealed class Line
        {
            [Tooltip("Only needed when an answer leads here.")] public string name = "";
            public string speaker = "";
            [TextArea] public string text = "";
            [Tooltip("Without answers, the next line in the list follows.")] public List<Answer> answers = new();
            [Tooltip("The conversation ends after this line.")] public bool end;
        }
        public List<Line> lines = new() { new Line { speaker = "Mara", text = "Hello! What brings you here?" } };
        public int Find(string line) => lines.FindIndex(l => l.name == line);
    }
}

#nullable enable
using System;
using UnityEngine;
using UnityEngine.Events;

namespace MeGUI
{
    /// <summary>Shows a conversation at the bottom of the screen, letter by letter. Space, Enter or a click goes on, 1 to 9 choose an answer.</summary>
    [AddComponentMenu("MeGUI/Game/Dialogue")]
    public sealed class MeGUIDialogue : MeGUIBehaviour
    {
        [Serializable] public sealed class Name : UnityEvent<string> { }
        public MeGUIConversation? conversation;
        [Tooltip("Begin at once. Otherwise call Play.")] public bool playAtStart = true;
        [Tooltip("Letters in a second. 0 shows all at once."), Min(0)] public float speed = 45;
        [MeGUIName(MeGUIList.Sounds), Tooltip("Played while letters appear. Empty is silent.")] public string sound = "type";
        [Tooltip("A line with a name begins.")] public Name reached = new();
        [Tooltip("The last line was read.")] public UnityEvent ended = new();

        private int _line = -1, _heard;
        private float _shown;
        public bool Playing => _line >= 0;
        /// <summary>The line that is shown now.</summary>
        public MeGUIConversation.Line? Line => conversation != null && _line >= 0 && _line < conversation.lines.Count ? conversation.lines[_line] : null;

        private void Start() { if (playAtStart && conversation != null) Play(conversation); }
        public void Play(MeGUIConversation what) { conversation = what; Go(what.lines.Count > 0 ? 0 : -1); }
        public void Stop() { if (_line < 0) return; _line = -1; ended.Invoke(); }
        private void Go(int line)
        {
            if (conversation == null || line < 0 || line >= conversation.lines.Count) { Stop(); return; }
            _line = line; _shown = 0; _heard = 0;
            if (conversation.lines[line].name.Length > 0) reached.Invoke(conversation.lines[line].name);
        }
        /// <summary>Shows the whole line, or goes to the next one.</summary>
        public void Next()
        {
            if (Line is not { } now) return;
            if (_shown < now.text.Length && speed > 0) _shown = now.text.Length;
            else if (now.answers.Count == 0) { if (now.end) Stop(); else Go(_line + 1); }
        }
        public void Choose(int answer)
        {
            if (Line is not { } now || answer < 0 || answer >= now.answers.Count) return;
            string to = now.answers[answer].next;
            if (to.Length == 0) { Stop(); return; }
            int line = conversation!.Find(to);
            if (line < 0) Debug.LogWarning($"MeGUI: \"{conversation.name}\" has no line with the name \"{to}\".", conversation);
            Go(line);
        }

        protected override void OnUI()
        {
            if (Line is not { } now) return;
            _shown = speed > 0 ? Mathf.Min(now.text.Length, _shown + speed * Time.unscaledDeltaTime) : now.text.Length;
            int letters = (int)_shown;
            if (letters > 0 && letters < now.text.Length && char.IsHighSurrogate(now.text[letters - 1])) letters++; // never half of an emoji
            bool all = letters >= now.text.Length;
            if (sound.Length > 0 && letters - _heard >= 3) { _heard = letters; Ui.Sound(sound, .25f); }
            Vector2 view = MeGUIScreen.Size;
            float w = Mathf.Min(760, view.x - 40), h = 150 + now.answers.Count * 42;
            Ui.WindowPosition((view.x - w) / 2, view.y - h - 30);
            using (Ui.Window($"##dialogue{(int)view.x}x{(int)view.y}/{now.answers.Count}", w, h, WindowFlags.NoControls | WindowFlags.NoMove | WindowFlags.NoResize)) // a new one for each size, so that it stays at the bottom
            using (Ui.Content())
            {
                if (now.speaker.Length > 0) Ui.Text(now.speaker, Ui.ThemeColor(ThemeColor.Accent));
                Ui.Text(now.text.Substring(0, letters));
                if (all) for (int i = 0; i < now.answers.Count; i++) if (Ui.Button($"{i + 1}.  {now.answers[i].text}##{i}") || (i < 9 && Ui.Shortcut(KeyCode.Alpha1 + i))) { Choose(i); return; }
                if (now.answers.Count == 0) { Ui.Space(4); if (Ui.Button(all ? "Next" : "Skip", ButtonStyle.Ghost, "chevron-right")) { Next(); return; } }
            }
            if (Ui.Shortcut(KeyCode.Space) || Ui.Shortcut(KeyCode.Return)) Next();
        }
    }
}

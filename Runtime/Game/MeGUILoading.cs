#nullable enable
using System.Collections;
using UnityEngine;
using UnityEngine.SceneManagement;

namespace MeGUI
{
    /// <summary>Loads a scene behind a loading screen: <c>loading.Load("Level 1")</c>, or from a UnityEvent.</summary>
    [AddComponentMenu("MeGUI/Game/Loading screen")]
    public sealed class MeGUILoading : MeGUIBehaviour
    {
        public string title = "Loading";
        [Tooltip("One of them is shown each time.")] public string[] tips = { "Press Escape for the menu." };
        [Tooltip("It stays at least this long, so that it does not flash."), Min(0)] public float seconds = .8f;
        [MeGUIName(MeGUIList.Backgrounds)] public string background = "aurora";

        private float _part = -1;
        private string _tip = "";
        public bool Loading => _part >= 0;

        public void Load(string scene)
        {
            if (Loading) return;
            if (!Application.CanStreamedLevelBeLoaded(scene)) { Debug.LogError($"MeGUI: there is no scene \"{scene}\" in the build settings.", this); return; }
            transform.SetParent(null); DontDestroyOnLoad(gameObject); // it has to live longer than the old scene
            StartCoroutine(Run(scene));
        }
        private IEnumerator Run(string scene)
        {
            _part = 0; _tip = tips.Length > 0 ? tips[Random.Range(0, tips.Length)] : "";
            float start = Time.unscaledTime;
            yield return null;
            AsyncOperation work = SceneManager.LoadSceneAsync(scene);
            work.allowSceneActivation = false;
            while (work.progress < .9f || Time.unscaledTime - start < seconds) { _part = Mathf.Min(work.progress / .9f, seconds > 0 ? (Time.unscaledTime - start) / seconds : 1); yield return null; }
            _part = 1;
            work.allowSceneActivation = true;
            while (!work.isDone) yield return null;
            _part = -1;
            Destroy(gameObject);
        }
        /// <summary>For work of your own: shows how far it is, from 0 to 1. Less than 0 hides it.</summary>
        public void Show(float part, string tip = "") { _part = part; _tip = tip; }

        protected override void OnUI()
        {
            if (!Loading) return;
            if (background.Length > 0) Ui.Background(background);
            Ui.Loading(title, _tip, _part);
        }
    }
}

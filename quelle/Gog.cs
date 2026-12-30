using System;
using System.Collections.Generic;
using System.IO;
using System.Text.RegularExpressions;
using Microsoft.Win32;

namespace DxwndAlternative
{
    public static class Gog
    {
        public static Func<List<KeyValuePair<string, string>>> Eingetragene = () => new List<KeyValuePair<string, string>>();

        public static string Bilder;

        public static string EchteBilder
        {
            get { return Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.CommonApplicationData), "GOG.com", "Galaxy", "webcache"); }
        }

        static readonly object schloss = new object();
        static string stand;
        static List<Fund> funde = new List<Fund>();

        public static List<KeyValuePair<string, string>> AusWindows()
        {
            var liste = new List<KeyValuePair<string, string>>();
            foreach (string wo in new[] { @"SOFTWARE\WOW6432Node\GOG.com\Games", @"SOFTWARE\GOG.com\Games" })
                using (RegistryKey spiele = Registry.LocalMachine.OpenSubKey(wo))
                {
                    if (spiele == null) continue;
                    foreach (string nummer in spiele.GetSubKeyNames())
                        using (RegistryKey spiel = spiele.OpenSubKey(nummer))
                        {
                            string ort = spiel == null ? null : spiel.GetValue("path") as string;
                            if (string.IsNullOrEmpty(ort) || !string.IsNullOrEmpty(spiel.GetValue("dependsOn") as string)) continue;
                            if (!liste.Exists(e => e.Key == nummer)) liste.Add(new KeyValuePair<string, string>(nummer, ort));
                        }
                }
            return liste;
        }

        static List<KeyValuePair<string, string>> Vorhandene()
        {
            var liste = new List<KeyValuePair<string, string>>();
            foreach (KeyValuePair<string, string> eintrag in Eingetragene())
            {
                string ort = Heroic.Ort(eintrag.Value);
                if (ort != null) liste.Add(new KeyValuePair<string, string>(eintrag.Key, ort));
            }
            return liste;
        }

        public static List<Fund> Installiert(List<string> nummern, bool kurz)
        {
            lock (schloss)
            {
                List<KeyValuePair<string, string>> alle = Vorhandene();
                string jetzt = string.Join("|", alle.ConvertAll(e => e.Key + "=" + e.Value).ToArray()) + "|" + string.Join(",", nummern.ToArray());
                if (kurz && jetzt == stand) return new List<Fund>(funde);
                var neu = new List<Fund>();
                foreach (KeyValuePair<string, string> eine in alle) neu.AddRange(Heroic.Funde(eine.Value, nummern, "gog", null, null));
                stand = jetzt;
                funde = neu;
                return new List<Fund>(neu);
            }
        }

        public static bool Von(string datei)
        {
            try { return Vorhandene().Exists(e => datei.StartsWith(e.Value + "\\", StringComparison.OrdinalIgnoreCase)); }
            catch (Exception) { return false; }
        }

        public static string CoverZu(string datei)
        {
            if (Bilder == null || !Directory.Exists(Bilder)) return null;
            try
            {
                foreach (KeyValuePair<string, string> eine in Vorhandene())
                {
                    if (!Regex.IsMatch(eine.Key, @"^\d+\z") || !datei.StartsWith(eine.Value + "\\", StringComparison.OrdinalIgnoreCase)) continue;
                    var gefunden = new List<string>();
                    foreach (string nutzer in Directory.GetDirectories(Bilder))
                    {
                        string ablage = Path.Combine(nutzer, "gog", eine.Key);
                        if (Directory.Exists(ablage)) gefunden.AddRange(Directory.GetFiles(ablage, "*_glx_vertical_cover.*"));
                    }
                    if (gefunden.Count == 0) continue;
                    gefunden.Sort((a, b) => File.GetLastWriteTimeUtc(b).CompareTo(File.GetLastWriteTimeUtc(a)));
                    return gefunden[0];
                }
            }
            catch (IOException) { }
            catch (UnauthorizedAccessException) { }
            return null;
        }
    }
}

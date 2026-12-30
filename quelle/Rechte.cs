using System;
using System.Collections.Generic;
using System.IO;
using Microsoft.Win32;

namespace DxwndAlternative
{
    public static class Rechte
    {
        const string Ort = @"SOFTWARE\Microsoft\Windows NT\CurrentVersion\AppCompatFlags\Layers";

        static readonly string[] Fragende = { "RUNASADMIN", "RUNASHIGHEST", "WIN95", "WIN98", "WINXP", "WINXPSP1", "WINXPSP2", "WINXPSP3" };

        public static Func<int, string, string> Lesen = (teil, exe) => null;

        public static Action<int, string, string> Schreiben = (teil, exe, inhalt) => { };

        public static bool Direkt;

        public static void AusWindows()
        {
            Lesen = delegate(int teil, string exe)
            {
                using (RegistryKey alles = Offen(teil))
                using (RegistryKey hier = alles.OpenSubKey(Ort)) return hier == null ? null : hier.GetValue(exe) as string;
            };
            Schreiben = delegate(int teil, string exe, string inhalt)
            {
                using (RegistryKey alles = Offen(teil))
                using (RegistryKey hier = alles.CreateSubKey(Ort))
                    if (inhalt == null) hier.DeleteValue(exe, false);
                    else hier.SetValue(exe, inhalt, RegistryValueKind.String);
            };
        }

        static RegistryKey Offen(int teil) { return RegistryKey.OpenBaseKey(teil == 2 ? RegistryHive.CurrentUser : RegistryHive.LocalMachine, teil != 1 ? RegistryView.Registry64 : RegistryView.Registry32); }

        static bool Gilt(string exe) { return Path.GetFileName(exe).Equals("hitman2.exe", StringComparison.OrdinalIgnoreCase); }

        static List<string> Woerter(string inhalt) { return new List<string>((inhalt ?? "").Split(new[] { ' ' }, StringSplitOptions.RemoveEmptyEntries)); }

        static int[] Teile(bool nutzer) { return nutzer ? new[] { 2 } : new[] { 0, 1 }; }

        static bool Fragt(string wort) { return Array.Exists(Fragende, f => f.Equals(wort, StringComparison.OrdinalIgnoreCase)); }

        public static List<string> Welche(string exe, bool nutzer)
        {
            var alle = new List<string>();
            if (!Gilt(exe)) return alle;
            foreach (int teil in Teile(nutzer))
                foreach (string wort in Woerter(Lesen(teil, exe)))
                    if (Fragt(wort) && !Drin(alle, wort)) alle.Add(wort);
            return alle;
        }

        public static bool Drin(List<string> woerter, string wort) { return woerter.Exists(w => w.Equals(wort, StringComparison.OrdinalIgnoreCase)); }

        public static bool Da(string exe) { return Welche(exe, false).Count + Welche(exe, true).Count > 0; }

        public static void Weg(string exe, bool nutzer)
        {
            if (!Gilt(exe)) return;
            foreach (int teil in Teile(nutzer))
            {
                List<string> rest = Woerter(Lesen(teil, exe));
                if (rest.RemoveAll(Fragt) == 0) continue;
                Schreiben(teil, exe, rest.TrueForAll(w => w == "~") ? null : string.Join(" ", rest.ToArray()));
            }
        }

        public static List<string> Fehlende(string exe, string weg, bool nutzer)
        {
            List<string> da = Welche(exe, nutzer);
            return Gilt(exe) ? new List<string>(weg.Split(',')).FindAll(w => Fragt(w) && !Drin(da, w)) : new List<string>();
        }

        public static void Zurueck(string exe, string weg, bool nutzer)
        {
            List<string> fehlt = Fehlende(exe, weg, nutzer);
            if (fehlt.Count == 0) return;
            int teil = nutzer ? 2 : string.IsNullOrEmpty(Lesen(0, exe)) && !string.IsNullOrEmpty(Lesen(1, exe)) ? 1 : 0;
            List<string> woerter = Woerter(Lesen(teil, exe));
            if (woerter.Count == 0) woerter.Add("~");
            woerter.InsertRange(woerter[0] == "~" ? 1 : 0, fehlt);
            Schreiben(teil, exe, string.Join(" ", woerter.ToArray()));
        }
    }
}

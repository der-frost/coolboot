using System;
using System.Collections.Generic;
using System.IO;
using System.Text;
using System.Text.RegularExpressions;
using Microsoft.Win32;

namespace DxwndAlternative
{
    public class NichtGefunden : Exception
    {
        public NichtGefunden(string text) : base(text) { }
    }

    public class Fund
    {
        public string Nummer, Ordner, Name;
        public string Exe;
        public string Start;
        public string Quelle;
        public bool Epic;
        public string Laden { get { return Quelle == null ? "Steam" : Epic ? "Epic" : "GOG"; } }
        public string Merkmal { get { return Quelle == null ? Nummer : Nummer + " " + Quelle; } }
    }

    public static class Steam
    {
        static string VonHand
        {
            get
            {
                return Sprache.T("Du kannst auch die EXE-Datei des Spiels auf dieses Programm ziehen. So findest du sie: in Steam mit rechts "
                        + "auf das Spiel klicken, dann \"Verwalten\" und \"Lokale Dateien durchsuchen\".",
                    "You can also drag the game's EXE file onto this program. To find it, right-click the game in Steam, "
                        + "then \"Manage\" and \"Browse local files\".");
            }
        }

        static readonly Encoding Utf8 = new UTF8Encoding(false);

        public static string Nummer(string text)
        {
            Match treffer = Regex.Match(text, @"(?:steam://(?:run|rungameid|launch)/|-applaunch\s+)(\d+)", RegexOptions.IgnoreCase);
            return treffer.Success ? treffer.Groups[1].Value : null;
        }

        public static List<string> Ordner(string verknuepfung)
        {
            var liste = new List<string>();
            Dazu(liste, Registry.GetValue(@"HKEY_CURRENT_USER\Software\Valve\Steam", "SteamPath", null) as string);
            Dazu(liste, Registry.GetValue(@"HKEY_LOCAL_MACHINE\SOFTWARE\WOW6432Node\Valve\Steam", "InstallPath", null) as string);
            Dazu(liste, Registry.GetValue(@"HKEY_LOCAL_MACHINE\SOFTWARE\Valve\Steam", "InstallPath", null) as string);
            Dazu(liste, OrdnerAusSymbol(verknuepfung));
            string programme = Environment.GetFolderPath(Environment.SpecialFolder.ProgramFilesX86);
            if (programme != "") Dazu(liste, Path.Combine(programme, "Steam"));
            if (liste.Exists(HatSpiele)) return liste;

            var laufwerke = new List<string>();
            foreach (DriveInfo laufwerk in DriveInfo.GetDrives())
                if (laufwerk.DriveType == DriveType.Fixed && laufwerk.IsReady) laufwerke.Add(laufwerk.Name);
            foreach (string ordner in Uebliche(laufwerke)) Dazu(liste, ordner);
            return liste;
        }

        public static List<string> Uebliche(IEnumerable<string> laufwerke)
        {
            var liste = new List<string>();
            foreach (string laufwerk in laufwerke)
                foreach (string ort in new[] { "Steam", "SteamLibrary", @"Program Files (x86)\Steam", @"Program Files\Steam", @"Games\Steam", @"Games\SteamLibrary" })
                {
                    string ordner = Path.Combine(laufwerk, ort);
                    if (HatSpiele(ordner)) liste.Add(ordner);
                }
            return liste;
        }

        static bool HatSpiele(string ordner) { return Directory.Exists(Path.Combine(ordner, "steamapps")); }

        public static string OrdnerAusSymbol(string verknuepfung)
        {
            Match treffer = Regex.Match(verknuepfung, @"^IconFile=(.+)\\steam\\games\\", RegexOptions.IgnoreCase | RegexOptions.Multiline);
            return treffer.Success ? treffer.Groups[1].Value : null;
        }

        public static string Exe(string verknuepfung, IEnumerable<string> steamordner)
        {
            string nummer = Nummer(verknuepfung);
            if (nummer == null)
                throw new NichtGefunden(Sprache.T("In dieser Verknüpfung steckt kein Steam-Spiel.\n\nBitte die EXE-Datei des Spiels auf dieses Programm ziehen.",
                    "There is no Steam game in this shortcut.\n\nPlease drag the game's EXE file onto this program."));

            bool steamDa = false;
            foreach (string steam in steamordner)
            {
                if (!Directory.Exists(Path.Combine(steam, "steamapps"))) continue;
                steamDa = true;
                foreach (string bibliothek in Bibliotheken(steam))
                {
                    string spiel = Spielordner(bibliothek, nummer);
                    if (spiel == null) continue;
                    string exe = EchoPatch.ExeZu(spiel, nummer) ?? StartDatei(steam, spiel, nummer);
                    if (exe != null) exe = Fallout2.EchteExe(Direct3D8.EchteExe(exe));
                    if (exe == null) throw new NichtGefunden(Sprache.T("Das Spiel wurde gefunden, aber darin keine EXE-Datei:\n", "The game was found, but there is no EXE file in it:\n") + spiel + "\n\n" + VonHand);

                    return Path.Combine(Path.GetDirectoryName(exe), Kern.EingerichtetFuer(Path.GetDirectoryName(exe)) ?? Path.GetFileName(exe));
                }
            }
            if (!steamDa) throw new NichtGefunden(Sprache.T("Steam wurde auf diesem Rechner nicht gefunden.\n\n", "Steam wasn't found on this computer.\n\n") + VonHand);
            throw new NichtGefunden(Sprache.T("Dieses Spiel ist in Steam nicht installiert, oder du hast es selbst als fremdes Spiel eingetragen.\n\nBitte erst installieren. ",
                "This game isn't installed in Steam, or you added it yourself as a non-Steam game.\n\nPlease install it first. ") + VonHand);
        }

        static void Dazu(List<string> liste, string ordner)
        {
            if (string.IsNullOrEmpty(ordner)) return;
            ordner = ordner.Replace('/', '\\').TrimEnd('\\');
            if (ordner.EndsWith(":", StringComparison.Ordinal)) ordner += "\\";
            if (Directory.Exists(ordner) && !liste.Exists(o => o.Equals(ordner, StringComparison.OrdinalIgnoreCase))) liste.Add(ordner);
        }

        static List<string> Bibliotheken(string steam)
        {
            var liste = new List<string>();
            Dazu(liste, steam);
            foreach (string stelle in new[] { "steamapps", "config" })
            {
                string datei = Path.Combine(steam, stelle, "libraryfolders.vdf");
                if (!File.Exists(datei)) continue;
                foreach (Match treffer in Regex.Matches(Lesen(datei), @"^[ \t]*""(?:path|\d+)""[ \t]+""((?:[^""\\]|\\.)*)""", RegexOptions.IgnoreCase | RegexOptions.Multiline))
                    if (treffer.Groups[1].Value.Contains("\\")) Dazu(liste, Entschluesselt(treffer.Groups[1].Value));
            }
            return liste;
        }

        public static List<Fund> Installiert(IEnumerable<string> nummern, IEnumerable<string> steamordner)
        {
            var bibliotheken = new List<string>();
            foreach (string steam in steamordner)
                try { if (Directory.Exists(Path.Combine(steam, "steamapps"))) foreach (string b in Bibliotheken(steam)) Dazu(bibliotheken, b); }
                catch (IOException) { }
                catch (UnauthorizedAccessException) { }

            var funde = new List<Fund>();
            foreach (string nummer in nummern)
                foreach (string bibliothek in bibliotheken)
                    try
                    {
                        string ordner = Spielordner(bibliothek, nummer);
                        if (ordner == null || !Fertig(Path.Combine(bibliothek, "steamapps", "appmanifest_" + nummer + ".acf"))) continue;
                        funde.Add(new Fund { Nummer = nummer, Ordner = ordner, Name = Module.Name(nummer) ?? Spieleliste.Anzeigename(Path.Combine(ordner, "x")) });
                        break;
                    }
                    catch (IOException) { }
                    catch (UnauthorizedAccessException) { }
            return funde;
        }

        static bool Fertig(string manifest)
        {
            Match stand = Regex.Match(Lesen(manifest), @"""StateFlags""\s+""(\d{1,9})""", RegexOptions.IgnoreCase);
            return !stand.Success || (int.Parse(stand.Groups[1].Value) & 4) != 0;
        }

        static string Spielordner(string bibliothek, string nummer)
        {
            string manifest = Path.Combine(bibliothek, "steamapps", "appmanifest_" + nummer + ".acf");
            if (!File.Exists(manifest)) return null;
            string name = Ordnername(manifest);
            if (name == null) return null;
            string ordner = Darin(Path.Combine(bibliothek, "steamapps", "common"), name);
            return ordner != null && Directory.Exists(ordner) ? ordner : null;
        }

        static string Ordnername(string manifest)
        {
            Match treffer = Regex.Match(Lesen(manifest), @"""installdir""\s+""((?:[^""\\]|\\.)*)""", RegexOptions.IgnoreCase);
            return treffer.Success ? Entschluesselt(treffer.Groups[1].Value) : null;
        }

        public static string NummerZu(string exe)
        {
            Match ort = Regex.Match(exe, @"^(.+\\steamapps)\\common\\([^\\]+)\\", RegexOptions.IgnoreCase);
            if (!ort.Success) return null;
            string eigene = EchoPatch.Nummer(exe);
            try
            {
                if (eigene != null) return File.Exists(Path.Combine(ort.Groups[1].Value, "appmanifest_" + eigene + ".acf")) ? eigene : null;
                foreach (string manifest in Directory.GetFiles(ort.Groups[1].Value, "appmanifest_*.acf"))
                    if (ort.Groups[2].Value.Equals(Ordnername(manifest), StringComparison.OrdinalIgnoreCase))
                        return Regex.Match(Path.GetFileName(manifest), @"\d+").Value;
            }
            catch (IOException) { }
            catch (UnauthorizedAccessException) { }
            return null;
        }

        public static bool Nachgewiesen(string exe, string nummer)
        {
            if (NummerZu(exe) != nummer) return false;
            string manifest = Path.Combine(Regex.Match(exe, @"^(.+\\steamapps)\\common\\", RegexOptions.IgnoreCase).Groups[1].Value, "appmanifest_" + nummer + ".acf");
            try { return Regex.IsMatch(Lesen(manifest), @"""appid""\s+""" + nummer + @"""", RegexOptions.IgnoreCase); }
            catch (IOException) { return false; }
            catch (UnauthorizedAccessException) { return false; }
        }

        public static string CoverZu(string exe)
        {
            string nummer = EchoPatch.Nummer(exe) ?? NummerZu(exe);
            if (nummer == null) return null;
            string hier = Regex.Match(exe, @"^(.+)\\steamapps\\common\\", RegexOptions.IgnoreCase).Groups[1].Value;
            return Cover(nummer, new[] { hier }) ?? Cover(nummer, Ordner(""));
        }

        public static string Cover(string nummer, IEnumerable<string> steamordner)
        {
            foreach (string steam in steamordner)
            {
                string ablage = Path.Combine(steam, "appcache", "librarycache"), eigene = Path.Combine(ablage, nummer);
                var bilder = new List<string>();
                try
                {
                    if (Directory.Exists(ablage)) bilder.AddRange(Directory.GetFiles(ablage, nummer + "_library_*"));
                    if (Directory.Exists(eigene)) bilder.AddRange(Directory.GetFiles(eigene, "library_*", SearchOption.AllDirectories));
                }
                catch (IOException) { }
                catch (UnauthorizedAccessException) { }
                bilder.RemoveAll(b => !Regex.IsMatch(Path.GetFileName(b), @"^(\d+_)?library_(600x900|capsule)(_(?!blur)[a-z0-9]+)?\.(jpg|png)$", RegexOptions.IgnoreCase));
                if (bilder.Count == 0) continue;
                bilder.Sort((a, b) => File.GetLastWriteTimeUtc(b).CompareTo(File.GetLastWriteTimeUtc(a)));
                return bilder[0];
            }
            return null;
        }

        public static bool Eingerichtet()
        {
            using (RegistryKey eintrag = Registry.ClassesRoot.OpenSubKey(@"steam\Shell\Open\Command")) return eintrag != null;
        }

        public static bool StartetDanebenVorbei(string exe, string nummer, IEnumerable<string> steamordner)
        {
            string ordner = Path.GetDirectoryName(exe);
            if (!Direct3D8.IstMafia(ordner) || !File.Exists(Path.Combine(ordner, @"..\Game.exe"))) return false;
            foreach (string steam in steamordner ?? Ordner(""))
                foreach (string name in StartlisteOderNichts(steam, nummer))
                {
                    string start = Darin(Path.GetDirectoryName(ordner), name);
                    if (start != null && File.Exists(start)) return !start.Equals(exe, StringComparison.OrdinalIgnoreCase);
                }
            return false;
        }

        static string StartDatei(string steam, string spiel, string nummer)
        {
            string start = null;
            foreach (string name in StartlisteOderNichts(steam, nummer))
            {
                start = Darin(spiel, name);
                if (start != null && File.Exists(start)) break;
                start = null;
            }
            if (start != null && Erkennung.OrdnerErkennbar(start)) return start;
            return Erkennung.WahrscheinlichsteExe(spiel, start != null) ?? start;
        }

        static string Lesen(string datei)
        {
            using (var quelle = new FileStream(datei, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete))
            using (var leser = new StreamReader(quelle, Utf8)) return leser.ReadToEnd();
        }

        static string Entschluesselt(string text)
        {
            return Regex.Replace(text, @"\\(.)", "$1");
        }

        static string Darin(string wurzel, string teil)
        {
            try
            {
                string pfad = Path.GetFullPath(Path.Combine(wurzel, teil.Replace('/', '\\').TrimStart('\\')));
                return pfad.StartsWith(Path.GetFullPath(wurzel) + "\\", StringComparison.OrdinalIgnoreCase) ? pfad : null;
            }
            catch (ArgumentException) { return null; }
            catch (NotSupportedException) { return null; }
            catch (PathTooLongException) { return null; }
        }

        static List<string> StartlisteOderNichts(string steam, string nummer)
        {
            try { return Startliste(Path.Combine(steam, "appcache", "appinfo.vdf"), uint.Parse(nummer)); }
            catch (Exception) { return new List<string>(); }
        }

        static List<string> Startliste(string datei, uint nummer)
        {
            var liste = new List<string>();
            using (var quelle = new FileStream(datei, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete))
            using (var leser = new BinaryReader(quelle))
            {
                uint kennung = leser.ReadUInt32();
                uint fassung = kennung & 0xFF;
                if (kennung >> 8 != 0x075644 || fassung < 0x27 || fassung > 0x29) return liste;
                leser.ReadUInt32();
                long namensliste = fassung >= 0x29 ? leser.ReadInt64() : 0;

                for (;;)
                {
                    uint spiel = leser.ReadUInt32();
                    if (spiel == 0) return liste;
                    long laenge = leser.ReadUInt32();
                    if (spiel == nummer) break;
                    quelle.Seek(laenge, SeekOrigin.Current);
                }
                quelle.Seek(4 + 4 + 8 + 20 + 4 + (fassung >= 0x28 ? 20 : 0), SeekOrigin.Current);

                string[] namen = null;
                if (namensliste > 0)
                {
                    long angaben = quelle.Position;
                    quelle.Seek(namensliste, SeekOrigin.Begin);
                    uint anzahl = leser.ReadUInt32();
                    if (anzahl > quelle.Length) throw new InvalidDataException();
                    namen = new string[anzahl];
                    for (int i = 0; i < namen.Length; i++) namen[i] = Zeichenkette(leser);
                    quelle.Seek(angaben, SeekOrigin.Begin);
                }

                Angabe starts = Angabe.Lesen(leser, namen, 0)["appinfo"]["config"]["launch"];
                foreach (string art in new[] { "default", "none", "", "option" })
                    foreach (Angabe start in starts.Kinder)
                        if (Passt(start, art)) liste.Add(start["executable"].Wert);
                return liste;
            }
        }

        static bool Passt(Angabe start, string art)
        {
            string typ = start["type"].Wert.ToLowerInvariant();
            string system = start["config"]["oslist"].Wert;
            return (art == "option" ? typ.StartsWith(art, StringComparison.Ordinal) : typ == art)
                && start["executable"].Wert.EndsWith(".exe", StringComparison.OrdinalIgnoreCase)
                && (system == "" || system.IndexOf("windows", StringComparison.OrdinalIgnoreCase) >= 0)
                && start["config"]["betakey"].Wert == "";
        }

        static string Zeichenkette(BinaryReader leser)
        {
            var zeichen = new List<byte>();
            for (byte b; (b = leser.ReadByte()) != 0; ) zeichen.Add(b);
            return Utf8.GetString(zeichen.ToArray());
        }

        class Angabe
        {
            public string Name = "";
            public string Wert = "";
            public readonly List<Angabe> Kinder = new List<Angabe>();

            public Angabe this[string name]
            {
                get { return Kinder.Find(k => k.Name.Equals(name, StringComparison.OrdinalIgnoreCase)) ?? new Angabe(); }
            }

            public static Angabe Lesen(BinaryReader leser, string[] namen, int tiefe)
            {
                if (tiefe > 60) throw new InvalidDataException();
                var ergebnis = new Angabe();
                for (;;)
                {
                    byte art = leser.ReadByte();
                    if (art == 8 || art == 11) return ergebnis;
                    string name = namen == null ? Zeichenkette(leser) : namen[leser.ReadUInt32()];
                    var kind = new Angabe();
                    switch (art)
                    {
                        case 0: kind = Lesen(leser, namen, tiefe + 1); break;
                        case 1: kind.Wert = Zeichenkette(leser); break;
                        case 2: case 3: case 4: case 6: kind.Wert = leser.ReadInt32().ToString(); break;
                        case 7: case 10: kind.Wert = leser.ReadInt64().ToString(); break;
                        default: throw new InvalidDataException();
                    }
                    kind.Name = name;
                    ergebnis.Kinder.Add(kind);
                }
            }
        }
    }
}

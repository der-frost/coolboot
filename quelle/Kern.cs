using System;
using System.Collections.Generic;
using System.IO;
using System.IO.Compression;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Text;
using System.Text.RegularExpressions;

namespace DxwndAlternative
{
    public enum Ausgang { Eingerichtet, Entfernt, Abgelehnt }

    public enum Modus { Keiner, Vollbild, Fenster, Ohne }

    public class Ergebnis
    {
        public Ausgang Ausgang;
        public string Text;
        public bool Wuenschbar;

        public Ergebnis(Ausgang ausgang, string text)
        {
            Ausgang = ausgang;
            Text = text;
        }
    }

    public class Vermerk
    {
        const string Kennung = "DXWND_ALTERNATIVE_1";
        const string IniAnfang = "; " + Kennung + "|";
        static readonly Encoding Utf8 = new UTF8Encoding(false);

        public string Exe = "";
        public string DllSicherung = "";
        public string IniSicherung = "";

        string AlsText()
        {
            return Exe + "|" + DllSicherung + "|" + IniSicherung;
        }

        static Vermerk AusText(string text, string dllName)
        {
            string[] teile = text.Split('|');
            if (teile.Length != 3) return null;
            foreach (string teil in teile)
                if (teil.IndexOfAny(new[] { '\\', '/', ':' }) >= 0) return null;
            if (teile[1] != "" && !teile[1].StartsWith(dllName + ".bak", StringComparison.OrdinalIgnoreCase)) return null;
            if (teile[2] != "" && !Array.Exists(new[] { "ddraw.ini.bak", Direct3D7.Ini + ".bak" }, n => teile[2].StartsWith(n, StringComparison.OrdinalIgnoreCase))) return null;
            return new Vermerk { Exe = teile[0], DllSicherung = teile[1], IniSicherung = teile[2] };
        }

        public byte[] AnDll(byte[] dll)
        {
            byte[] text = Utf8.GetBytes(AlsText());
            using (var ziel = new MemoryStream())
            {
                ziel.Write(dll, 0, dll.Length);
                ziel.Write(text, 0, text.Length);
                ziel.Write(BitConverter.GetBytes(text.Length), 0, 4);
                byte[] kennung = Encoding.ASCII.GetBytes(Kennung);
                ziel.Write(kennung, 0, kennung.Length);
                return ziel.ToArray();
            }
        }

        public static Vermerk AusDll(string pfad)
        {
            if (!File.Exists(pfad)) return null;
            byte[] kennung = Encoding.ASCII.GetBytes(Kennung);
            using (var quelle = new FileStream(pfad, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete))
            {
                int ende = 4 + kennung.Length;
                if (quelle.Length < ende) return null;
                quelle.Seek(-ende, SeekOrigin.End);
                byte[] schluss = Lesen(quelle, ende);
                for (int i = 0; i < kennung.Length; i++)
                    if (schluss[4 + i] != kennung[i]) return null;

                int laenge = BitConverter.ToInt32(schluss, 0);
                if (laenge < 0 || laenge > 4096 || laenge > quelle.Length - ende) return null;
                quelle.Seek(-(ende + laenge), SeekOrigin.End);
                return AusText(Utf8.GetString(Lesen(quelle, laenge)), Path.GetFileName(pfad));
            }
        }

        public byte[] AnIni(string ini)
        {
            return Utf8.GetBytes(IniAnfang + AlsText() + "\r\n" + ini);
        }

        public static Vermerk AusIni(string pfad)
        {
            if (!File.Exists(pfad)) return null;
            string zeile;
            using (var leser = new StreamReader(pfad, Utf8)) zeile = leser.ReadLine();
            if (zeile == null || !zeile.StartsWith(IniAnfang, StringComparison.Ordinal)) return null;
            return AusText(zeile.Substring(IniAnfang.Length), "ddraw.dll");
        }

        static byte[] Lesen(Stream quelle, int anzahl)
        {
            byte[] puffer = new byte[anzahl];
            int gelesen = 0;
            while (gelesen < anzahl)
            {
                int n = quelle.Read(puffer, gelesen, anzahl - gelesen);
                if (n == 0) throw new EndOfStreamException();
                gelesen += n;
            }
            return puffer;
        }
    }

    static class Erkennung
    {
        const long GroessteDatei = 200L * 1024 * 1024;

        static readonly string[] Ueberspringen =
        {
            "ddraw.dll", Kern.CncDll, "d3d8.dll", "d3d9.dll", "d3dimm.dll", "opengl32.dll",
            "glide.dll", "glide2x.dll", "glide3x.dll", "dxgi.dll", "d3d10.dll", "d3d11.dll"
        };

        static readonly string[,] AndereTechnik =
        {
            { "d3d8.dll", "Direct3D 8" }, { "d3d10.dll", "Direct3D 10" }, { "d3d11.dll", "Direct3D 11" },
            { "d3d12.dll", "Direct3D 12" }, { "opengl32.dll", "OpenGL" },
            { "glide2x.dll", "Glide" }, { "glide3x.dll", "Glide" }
        };

        public static string Ablehnung(string exe, out string[] dlls)
        {
            string nichtsGeaendert = Sprache.T("\n\nEs wurde nichts verändert.", "\n\nNothing was changed.");
            string nochNicht = Sprache.T("Dieses Spiel kann das Programm noch nicht.", "This program can't handle this game yet.") + nichtsGeaendert
                + Sprache.T("\n\nFür die Fehlersuche: ", "\n\nFor troubleshooting: ");
            dlls = new string[0];

            int maschine = Maschine(exe);
            if (maschine == KeinWindows)
                return Sprache.T("Das ist kein normales Windows-Programm, vermutlich ein DOS-Spiel. Dafür eignet sich DOSBox.",
                    "This isn't a regular Windows program, probably it's a DOS game. DOSBox is made for those.") + nichtsGeaendert;
            if (!Passend(maschine)) return nochNicht + Sprache.T("weder 32 noch 64 Bit", "neither 32-bit nor 64-bit");

            var andere = new List<string>();
            var unsere = new List<string>();
            Suchen(exe, unsere, andere);
            if (unsere.Count == 0 && andere.Count > 0) return nochNicht + string.Join(", ", andere.ToArray());
            if (unsere.Count == 0 && maschine == Bit64) return nochNicht + Sprache.T("64 Bit, kein Direct3D 9 gefunden", "64-bit, no Direct3D 9 found");

            dlls = unsere.Count > 0 ? unsere.ToArray() : Kern.Dlls;
            return null;
        }

        static void Suchen(string exe, List<string> unsere, List<string> andere)
        {
            bool bit64 = IstBit64(exe);
            if (!bit64 && MitAufloesungsPatch(exe))
            {
                unsere.AddRange(Kern.Dlls);
                return;
            }
            if (!bit64 && Fallout2.Gilt(Path.GetDirectoryName(exe)))
            {
                unsere.Add("d3d9.dll");
                return;
            }
            if (!bit64 && Direct3D8.Gilt(Path.GetDirectoryName(exe)))
            {
                unsere.Add("d3d9.dll");
                return;
            }
            if (!bit64 && File.Exists(Path.Combine(Path.GetDirectoryName(exe), "LEGOBatman.exe")))
            {
                unsere.Add("d3d9.dll");
                return;
            }
            if (Direct3D11.Gilt(Path.GetDirectoryName(exe)))
            {
                unsere.Add("dxgi.dll");
                return;
            }
            if (!bit64 && Direct3D7.Gilt(Path.GetDirectoryName(exe)))
            {
                unsere.Add("d3d9.dll");
                return;
            }
            Durchsuchen(exe, unsere, andere);
            if (unsere.Contains("d3d9.dll") || bit64) unsere.Remove("ddraw.dll");

            if (unsere.Count == 0 && !(bit64 && andere.Count > 0))
                foreach (string dll in DllsDazu(exe))
                    if (Array.IndexOf(Ueberspringen, Path.GetFileName(dll).ToLowerInvariant()) < 0)
                        Durchsuchen(dll, unsere, andere);
            if (bit64) unsere.Remove("ddraw.dll");
        }

        static bool MitAufloesungsPatch(string exe)
        {
            return File.Exists(Path.Combine(Path.GetDirectoryName(exe), "f1_res.dll"));
        }

        public static bool IstWindowsProgramm(string exe)
        {
            return Maschine(exe) != KeinWindows;
        }

        public static string Technik(string exe)
        {
            var unsere = new List<string>();
            var alle = new List<string>();
            Suchen(exe, unsere, alle);
            if (unsere.Contains("d3d9.dll")) alle.Insert(0, Direct3D8.Gilt(Path.GetDirectoryName(exe)) ? "Direct3D 8" : Direct3D7.Gilt(Path.GetDirectoryName(exe)) ? "Direct3D 7" : "Direct3D 9");
            if (unsere.Contains("ddraw.dll")) alle.Insert(0, "DirectDraw");
            if (unsere.Contains("dxgi.dll")) alle.Insert(0, "Direct3D 11");
            int maschine = Maschine(exe);
            if (maschine != Bit32) alle.Insert(0, maschine == Bit64 ? "64-bit" : "neither 32-bit nor 64-bit");
            return alle.Count == 0 ? "nothing found" : string.Join(", ", alle.ToArray());
        }

        static List<string> DllsDazu(string exe)
        {
            string ordner = Path.GetDirectoryName(exe), bin = Path.Combine(ordner, "bin");
            var dlls = new List<string>(Directory.GetFiles(ordner, "*.dll"));
            try { if (Directory.Exists(bin)) dlls.AddRange(Directory.GetFiles(bin, "*.dll")); }
            catch (IOException) { }
            catch (UnauthorizedAccessException) { }
            return dlls;
        }

        public static bool OrdnerErkennbar(string exe)
        {
            if (!Passend(Maschine(exe))) return true;
            var namen = new List<string> { exe };
            namen.AddRange(Directory.GetFiles(Path.GetDirectoryName(exe), "*.exe"));
            namen.AddRange(DllsDazu(exe));
            foreach (string name in namen)
            {
                if (Array.IndexOf(Ueberspringen, Path.GetFileName(name).ToLowerInvariant()) >= 0) continue;
                var treffer = new List<string>();
                Durchsuchen(name, treffer, treffer);
                if (treffer.Count > 0) return true;
            }
            return false;
        }

        static readonly Regex Beiwerk = new Regex(@"redist|directx|dxsetup|dotnet|unins|setup|install|config|crash|update", RegexOptions.IgnoreCase);

        public static string WahrscheinlichsteExe(string spielordner, bool nurErkannte)
        {
            var alle = new List<FileInfo>();
            try
            {
                foreach (string pfad in Directory.GetFiles(spielordner, "*.exe", SearchOption.AllDirectories))
                    if (!Beiwerk.IsMatch(pfad.Substring(spielordner.Length))) alle.Add(new FileInfo(pfad));
            }
            catch (IOException) { }
            catch (UnauthorizedAccessException) { }
            alle.Sort((a, b) => b.Length.CompareTo(a.Length));

            foreach (FileInfo exe in alle)
            {
                if (Direct3D8.Gilt(exe.DirectoryName)) return Direct3D8.Exe(exe.DirectoryName);
                if (Direct3D11.Gilt(exe.DirectoryName)) return Direct3D11.Exe(exe.DirectoryName);
                if (Direct3D7.Gilt(exe.DirectoryName)) return Direct3D7.Exe(exe.DirectoryName);
                var unsere = new List<string>();
                int maschine = Maschine(exe.FullName);
                if (Passend(maschine)) Durchsuchen(exe.FullName, unsere, new List<string>());
                if (maschine == Bit64) unsere.Remove("ddraw.dll");
                if (unsere.Count > 0) return exe.FullName;
            }
            return nurErkannte || alle.Count == 0 ? null : alle[0].FullName;
        }

        const int KeinWindows = 0;
        const int Bit32 = 0x14c;
        const int Bit64 = 0x8664;

        static bool Passend(int maschine)
        {
            return maschine == Bit32 || maschine == Bit64;
        }

        public static bool IstBit64(string exe)
        {
            return Maschine(exe) == Bit64;
        }

        static int Maschine(string exe)
        {
            using (var datei = new FileStream(exe, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete))
            using (var leser = new BinaryReader(datei))
            {
                if (datei.Length < 64 || leser.ReadUInt16() != 0x5A4D) return KeinWindows;
                datei.Seek(0x3C, SeekOrigin.Begin);
                uint kopf = leser.ReadUInt32();
                if (kopf + 6L > datei.Length) return KeinWindows;
                datei.Seek(kopf, SeekOrigin.Begin);
                if (leser.ReadUInt32() != 0x00004550) return KeinWindows;
                return leser.ReadUInt16();
            }
        }

        static void Durchsuchen(string pfad, List<string> unsere, List<string> andere)
        {
            string inhalt;
            try
            {
                if (new FileInfo(pfad).Length > GroessteDatei) return;
                inhalt = Encoding.GetEncoding(28591).GetString(File.ReadAllBytes(pfad));
            }
            catch (IOException) { return; }
            catch (UnauthorizedAccessException) { return; }

            foreach (string dll in Kern.Dlls)
                if (!unsere.Contains(dll) && Enthaelt(inhalt, dll)) unsere.Add(dll);
            for (int i = 0; i < AndereTechnik.GetLength(0); i++)
                if (!andere.Contains(AndereTechnik[i, 1]) && Enthaelt(inhalt, AndereTechnik[i, 0]))
                    andere.Add(AndereTechnik[i, 1]);
        }

        static bool Enthaelt(string inhalt, string name)
        {
            string breit = string.Join("\0", Array.ConvertAll(name.ToCharArray(), z => z.ToString()));
            return inhalt.IndexOf(name, StringComparison.OrdinalIgnoreCase) >= 0
                || inhalt.IndexOf(breit, StringComparison.OrdinalIgnoreCase) >= 0;
        }
    }

    static class Spieleinstellung
    {
        const string Datei = "agds.cfg";
        const string Merker = ";dxwnd_alternative vorher: ";
        static readonly Encoding Bytes = Encoding.GetEncoding(28591);
        const RegexOptions Zeilen = RegexOptions.Multiline | RegexOptions.IgnoreCase;

        public static bool Anpassen(Schritte schritte, string ordner)
        {
            return Aendern(schritte, ordner, inhalt => inhalt.Contains(Merker) ? inhalt
                : Regex.Replace(inhalt, @"^film_yuy2[ \t]*=(?![ \t]*0[ \t]*\r?$)[^\r\n]*", zeile => Merker + zeile.Value + "\r\nfilm_yuy2=0", Zeilen));
        }

        public static void Zurueck(Schritte schritte, string ordner)
        {
            string merker = "^" + Regex.Escape(Merker);
            Aendern(schritte, ordner, inhalt => Regex.Replace(
                Regex.Replace(inhalt, merker + @"([^\r\n]*)\r?\nfilm_yuy2=0[ \t]*(?=\r?$)", "$1", Zeilen),
                merker + @"[^\r\n]*\r?\n?", "", Zeilen));
        }

        static bool Aendern(Schritte schritte, string ordner, Func<string, string> umschreiben)
        {
            string pfad = Path.Combine(ordner, Datei);
            if (!File.Exists(pfad)) return false;
            string alt = Bytes.GetString(File.ReadAllBytes(pfad));
            string neu = umschreiben(alt);
            if (neu == alt) return false;
            schritte.Ersetzen(pfad, Bytes.GetBytes(neu));
            return true;
        }
    }

    static class Fallout2
    {
        const string Patch = "f2_res.dll", Sfall = "sfall.dat", MitPatch = "fallout2HR.exe";

        public static bool Gilt(string ordner)
        {
            return File.Exists(Path.Combine(ordner, Patch)) || File.Exists(Path.Combine(ordner, Sfall));
        }

        public static string EchteExe(string exe)
        {
            string ordner = Path.GetDirectoryName(exe), name = Path.GetFileName(exe).ToLowerInvariant();
            if (string.IsNullOrEmpty(ordner) || (name != "fallout2.exe" && name != "f2_res_config.exe") || !File.Exists(Path.Combine(ordner, Patch))
                || File.Exists(Path.Combine(ordner, Sfall))) return exe;
            string mit = Path.Combine(ordner, MitPatch);
            return File.Exists(mit) ? mit : exe;
        }
    }

    static class DarkMessiah
    {
        public static string Exe(string ordner)
        {
            string exe = Path.Combine(ordner, "mm.exe");
            return File.Exists(exe) && File.Exists(Path.Combine(ordner, @"mm\gameinfo.txt")) ? exe : null;
        }
    }

    static class Spieldateien
    {
        static readonly string[,] Bit32 =
        {
            { "DS.exe", "darksector" }, { "LEGOLOTR.exe", "lego" }, { "LEGOHobbit.exe", "lego" }, { "Risen.exe", "risen1" }, { "risen2.exe", "risen2" },
            { "Metro2033.exe", "metro" }, { "f1_res.dll", "fallout" }, { "f2_res.dll", "fallout2" }, { "sfall.dat", "fallout2" }, { "HitmanContracts.exe", "contracts" }, { "hitman2.exe", "hitman2" },
            { "HitmanBloodMoney.exe", "bloodmoney" }, { "FEAR.exe", "fear" }, { "FEARXP.exe", "fear" }, { "FEARXP2.exe", "fear" }, { "FEAR2.exe", "fear2" },
            { "SpaceMarine.exe", "spacemarine" }, { "LEGOBatman.exe", "legobatman" }
        };
        static readonly string[,] Bit64 = { { "Risen.exe", "risen1" }, { "Risen3.exe", "risen3" } };

        public static string Fuer(string exe)
        {
            string ordner = Path.GetDirectoryName(exe);
            bool bit64 = Erkennung.IstBit64(exe);
            string[,] spiele = bit64 ? Bit64 : Bit32;
            string spiel = "";
            if (Direct3D11.Gilt(ordner)) return "dxgi_absolution.dll";
            if (!bit64 && Direct3D7.Gilt(ordner)) return Direct3D7.IstCodename(ordner) ? "d3d9_codename.dll" : "d3d9_syberia.dll";
            if (!bit64 && Direct3D8.IstSyberia2(ordner)) return "d3d9_syberia2.dll";
            if (!bit64 && Direct3D8.IstMafia(ordner)) return "d3d9_mafia.dll";
            for (int i = 0; i < spiele.GetLength(0) && spiel == ""; i++)
            {
                string datei = Path.Combine(ordner, spiele[i, 0]);
                if (File.Exists(datei) && Erkennung.IstBit64(datei) == bit64) spiel = "_" + spiele[i, 1];
            }
            if (spiel == "" && !bit64 && File.Exists(Path.Combine(ordner, "testapp.exe")) && File.Exists(Path.Combine(ordner, "HitmanBloodMoney.ini"))) spiel = "_bloodmoney";
            return "d3d9" + spiel + (bit64 ? "_64.dll" : ".dll");
        }
    }

    static class Direct3D8
    {
        static readonly string[] Exen = { "HitmanContracts.exe", "hitman2.exe" };

        public static string Exe(string ordner)
        {
            foreach (string name in Exen)
            {
                string exe = Path.Combine(ordner, name);
                if (File.Exists(exe) && !Erkennung.IstBit64(exe)) return exe;
            }
            return IstSyberia2(ordner) || IstMafia(ordner) ? Path.Combine(ordner, "Game.exe") : null;
        }

        public static bool IstMafia(string ordner)
        {
            string exe = Path.Combine(ordner, "Game.exe");
            return File.Exists(exe) && File.Exists(Path.Combine(ordner, "LS3DF.dll")) && !Erkennung.IstBit64(exe);
        }

        public static string EchteExe(string exe)
        {
            string name = Path.GetFileName(exe).ToLowerInvariant(), ordner = Path.GetDirectoryName(exe);
            if ((name != "game.exe" && name != "setup.exe") || string.IsNullOrEmpty(ordner)) return exe;
            foreach (string da in new[] { ordner, Path.Combine(ordner, "Mafia") })
                if (IstMafia(da)) return Path.Combine(da, "Game.exe");
            return exe;
        }

        public static bool IstSyberia2(string ordner)
        {
            string exe = Path.Combine(ordner, "Game.exe");
            return File.Exists(exe) && File.Exists(Path.Combine(ordner, @"Dlls\Syberia2.dll")) && File.Exists(Path.Combine(ordner, @"Dlls\CKDX8Rasterizer.dll")) && !Erkennung.IstBit64(exe);
        }

        public static bool Gilt(string ordner)
        {
            return Exe(ordner) != null;
        }
    }

    static class Direct3D11
    {
        public static string Exe(string ordner)
        {
            string exe = Path.Combine(ordner, "HMA.exe");
            return File.Exists(exe) && !Erkennung.IstBit64(exe) ? exe : null;
        }

        public static bool Gilt(string ordner)
        {
            return Exe(ordner) != null;
        }
    }

    static class Direct3D7
    {
        public const string Paket = "dx7.games.zip", Starter = "ddraw.dll", Dll = "dxwrapper.dll", Ini = "dxwrapper.ini";
        static readonly Encoding Bytes = Encoding.GetEncoding(28591);

        public static string Exe(string ordner)
        {
            if (File.Exists(Path.Combine(ordner, "RenderD3D.dll")) && Passt(ordner, "Hitman.exe")) return Path.Combine(ordner, "Hitman.exe");
            if (File.Exists(Path.Combine(ordner, @"Dlls\Syberia.dll")) && File.Exists(Path.Combine(ordner, @"Dlls\CKDX7Rasterizer.dll")) && Passt(ordner, "Game.exe"))
                return Path.Combine(ordner, "Game.exe");
            return null;
        }

        static bool Passt(string ordner, string name)
        {
            string exe = Path.Combine(ordner, name);
            return File.Exists(exe) && !Erkennung.IstBit64(exe);
        }

        public static bool IstCodename(string ordner)
        {
            return Path.GetFileName(Exe(ordner) ?? "") == "Hitman.exe";
        }

        public static bool Gilt(string ordner)
        {
            return Exe(ordner) != null;
        }

        const string Einstellungen = "Hitman.ini", Still = "//coldboot vorher: ", Dazu = "//coldboot dazu\r\nDrawDll RenderD3D.dll\r\n";
        const RegexOptions Zeilen = RegexOptions.Multiline | RegexOptions.IgnoreCase;
        static readonly Regex Stoerend = new Regex(@"^(?=[ \t]*(DrawDll[ \t]+(?!RenderD3D\.dll[ \t]*\r?$)|Window([ \t]|\r?$)))", Zeilen);
        static readonly Regex Richtig = new Regex(@"^[ \t]*DrawDll[ \t]+RenderD3D\.dll[ \t]*\r?$", Zeilen);

        static readonly Regex Aufloesung = new Regex(@"(?<=^[ \t]*Resolution[ \t]+)([0-9]{3,5})x([0-9]{3,5})(?=[ \t]*\r?$)", Zeilen);
        static readonly int[,] Groessen = { { 512, 384 }, { 640, 480 }, { 800, 600 }, { 1024, 768 }, { 1280, 1024 }, { 1600, 1200 } };

        static string Richten(int breite, int hoehe)
        {
            if (breite <= 1600) return breite + "x" + hoehe;
            int i = Groessen.GetLength(0) - 1;
            while (i > 0 && Groessen[i, 1] != hoehe) i--;
            return i > 0 ? Groessen[i, 0] + "x" + hoehe : "1600x1200";
        }

        static string Gerichtet(string inhalt)
        {
            inhalt = Stoerend.Replace(inhalt, Still);
            return Richtig.IsMatch(inhalt) ? inhalt : Dazu + inhalt;
        }

        public static bool Noetig(string ordner)
        {
            string inhalt = Lesen(ordner);
            return IstCodename(ordner) && inhalt != null && Gerichtet(inhalt) != inhalt;
        }

        public static void Anpassen(Schritte schritte, string ordner)
        {
            if (Noetig(ordner)) schritte.Ersetzen(Path.Combine(ordner, Einstellungen), Bytes.GetBytes(Gerichtet(Lesen(ordner))));
        }

        public static void Zurueck(Schritte schritte, string ordner)
        {
            string inhalt = Lesen(ordner);
            if (inhalt == null || !IstCodename(ordner)) return;
            string vorher = Regex.Replace(inhalt.Replace(Dazu, ""), "^" + Regex.Escape(Still), "", Zeilen);
            vorher = Aufloesung.Replace(vorher, m => Richten(int.Parse(m.Groups[1].Value), int.Parse(m.Groups[2].Value)));
            if (vorher != inhalt) schritte.Ersetzen(Path.Combine(ordner, Einstellungen), Bytes.GetBytes(vorher));
        }

        static string Lesen(string ordner)
        {
            string pfad = Path.Combine(ordner, Einstellungen);
            if (!File.Exists(pfad)) return null;
            using (var datei = new FileStream(pfad, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete))
            using (var leser = new StreamReader(datei, Bytes, false)) return leser.ReadToEnd();
        }
    }

    static class MehrSpeicher
    {
        const int Platz = 0x28;
        const byte Bit = 0x20;
        static readonly byte[] Vermerk = Encoding.ASCII.GetBytes("DXWA");

        static string Exe(string ordner)
        {
            foreach (string name in new[] { "FEARXP.exe", "FEARXP2.exe" })
            {
                string xp = Path.Combine(ordner, name);
                if (File.Exists(xp)) return xp;
            }
            return DarkMessiah.Exe(ordner);
        }

        public static bool Noetig(string ordner)
        {
            string exe = Exe(ordner);
            return exe != null && Umschreiben(exe, true) != null;
        }

        public static bool Anpassen(Schritte schritte, string ordner)
        {
            return Aendern(schritte, ordner, true);
        }

        public static void Zurueck(Schritte schritte, string ordner)
        {
            Aendern(schritte, ordner, false);
            string fear = Path.Combine(ordner, "FEAR.exe");
            byte[] alt = File.Exists(fear) ? Umschreiben(fear, false) : null;
            if (alt != null) schritte.Ersetzen(fear, alt);
        }

        static bool Aendern(Schritte schritte, string ordner, bool an)
        {
            string exe = Exe(ordner);
            byte[] neu = exe == null ? null : Umschreiben(exe, an);
            if (neu == null) return false;
            string sicherung = an ? null : Sicherung(exe, neu);
            if (sicherung != null)
            {
                schritte.Weglegen(exe);
                schritte.Umbenennen(sicherung, exe);
            }
            else if (an && DarkMessiah.Exe(ordner) == null) schritte.Ersetzen(exe, neu, Path.Combine(ordner, Kern.FreierName(exe)));
            else schritte.Ersetzen(exe, neu);
            return true;
        }

        static string Sicherung(string exe, byte[] vorher)
        {
            string gefunden = null;
            string name = exe + ".bak";
            for (int i = 2; File.Exists(name); i++)
            {
                if (new FileInfo(name).Length == vorher.Length && Convert.ToBase64String(File.ReadAllBytes(name)) == Convert.ToBase64String(vorher)) gefunden = name;
                name = exe + ".bak" + i;
            }
            return gefunden;
        }

        static byte[] Umschreiben(string exe, bool an)
        {
            byte[] b;
            using (var datei = new FileStream(exe, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete))
            {
                b = new byte[datei.Length];
                for (int da = 0, n; da < b.Length; da += n)
                    if ((n = datei.Read(b, da, b.Length - da)) == 0) return null;
            }
            if (b.Length < 64 || b[0] != 'M' || b[1] != 'Z') return null;
            int kopf = BitConverter.ToInt32(b, 0x3C);
            if (kopf < 64 || kopf > b.Length - 24 || b[kopf] != 'P' || b[kopf + 1] != 'E') return null;

            bool vonUns = true, frei = true;
            for (int i = 0; i < Vermerk.Length; i++)
            {
                if (b[Platz + i] != Vermerk[i]) vonUns = false;
                if (b[Platz + i] != 0) frei = false;
            }
            if (an ? !frei || (b[kopf + 22] & Bit) != 0 : !vonUns) return null;

            for (int i = 0; i < Vermerk.Length; i++) b[Platz + i] = an ? Vermerk[i] : (byte)0;
            b[kopf + 22] = (byte)(an ? b[kopf + 22] | Bit : b[kopf + 22] & ~Bit);
            return b;
        }

        public static bool Laeuft(string ordner)
        {
            string exe = Exe(ordner);
            if (exe == null || (File.GetAttributes(exe) & FileAttributes.ReadOnly) != 0) return false;
            try { using (new FileStream(exe, FileMode.Open, FileAccess.ReadWrite, FileShare.ReadWrite)) return false; }
            catch (IOException) { return true; }
        }
    }

    static class RisenMaus
    {
        static readonly Encoding Bytes = Encoding.GetEncoding(28591);

        static string Vorgabe(string ordner)
        {
            string eltern = Path.GetDirectoryName(ordner);
            return eltern == null ? null : Path.Combine(eltern, @"data\ini\ConfigDefault.xml");
        }

        public static bool Gilt(string ordner)
        {
            return File.Exists(Path.Combine(ordner, "risen2.exe")) && File.Exists(Vorgabe(ordner));
        }

        public static void Zurueck(Schritte schritte, string ordner)
        {
            if (!Gilt(ordner)) return;
            Zuruecksetzen(schritte, Vorgabe(ordner));
            string nutzer = Environment.GetEnvironmentVariable("LOCALAPPDATA");
            if (!string.IsNullOrEmpty(nutzer)) Zuruecksetzen(schritte, Path.Combine(nutzer, @"Risen2\Config\ConfigUser.xml"));
        }

        static void Zuruecksetzen(Schritte schritte, string pfad)
        {
            if (!File.Exists(pfad)) return;
            string inhalt = Bytes.GetString(File.ReadAllBytes(pfad));
            Match x = Regex.Match(inhalt, "(?<=\\sSensitivityX=\")[0-9]{1,3}\\.[0-9]{6}(?=f?\")");
            Match y = Regex.Match(inhalt, "(?<=\\sSensitivityY=\")[0-9]{1,3}\\.[0-9]{6}(?=f?\")");
            if (!x.Success || !y.Success) return;

            int links = int.Parse(x.Value.Replace(".", "")) - 1, rechts = int.Parse(y.Value.Replace(".", "")) - 1;
            if (links <= 0 || links % 40 != 0 || rechts != links * 5) return;
            decimal vorher = rechts / 2 / 1000000m;
            foreach (Match zahl in x.Index > y.Index ? new[] { x, y } : new[] { y, x })
            {
                int ende = zahl.Index + zahl.Length;
                string neu = vorher.ToString(inhalt[ende] == 'f' ? "0.0#####" : "0.000000", System.Globalization.CultureInfo.InvariantCulture);
                inhalt = inhalt.Substring(0, zahl.Index) + neu + inhalt.Substring(ende);
            }
            schritte.Ersetzen(pfad, Bytes.GetBytes(inhalt));
        }
    }

    static class Vorspann
    {
        public const string Schalter = "INTRO";
        static readonly Encoding Bytes = Encoding.GetEncoding(28591);

        static Match Zeile(string[] spiel, string inhalt)
        {
            return Regex.Match(inhalt, @"(?<=^[ \t]*" + spiel[2] + @"[ \t]*=[ \t]*)[^ \t\r\n]+(?=[ \t]*\r?$)", RegexOptions.Multiline | RegexOptions.IgnoreCase);
        }

        static readonly string[][] Spiele =
        {
            new[] { "hitman2.exe", "Hitman2.ini", "DefaultScene", "AllLevels/Logos.gms", "mainmenu.gms" },
            new[] { "HitmanContracts.exe", "HitmanContracts.ini", "DefaultScene", @"AllLevels\Logos.gms", "mainmenu.gms" },
            new[] { "f2_res.dll", "ddraw.ini", "SkipOpeningMovies", "0", "1" },
            new[] { "sfall.dat", "ddraw.ini", "SkipOpeningMovies", "0", "1" },
        };

        public static bool MachtDll(string ordner)
        {
            return File.Exists(Path.Combine(ordner, "HitmanBloodMoney.exe")) || Direct3D11.Gilt(ordner) || Direct3D7.IstCodename(ordner) || File.Exists(Path.Combine(ordner, "LEGOBatman.exe"));
        }

        public static bool Weg(string ordner)
        {
            if (Startfilme.Gilt(ordner)) return Startfilme.Weg(ordner);
            string[] spiel = Zu(ordner);
            return spiel != null && Gleich(Zeile(spiel, Lesen(Path.Combine(ordner, spiel[1]))).Value, spiel[4]);
        }

        public static bool Stellen(Schritte schritte, string ordner, bool weg)
        {
            if (Startfilme.Gilt(ordner)) { Startfilme.Stellen(schritte, ordner, weg); return false; }
            string[] spiel = Zu(ordner);
            if (spiel == null) return false;
            string pfad = Path.Combine(ordner, spiel[1]), inhalt = Lesen(pfad);
            Match da = Zeile(spiel, inhalt);
            if (!da.Success || !Gleich(da.Value, weg ? spiel[3] : spiel[4])) return false;
            schritte.Ersetzen(pfad, Bytes.GetBytes(inhalt.Substring(0, da.Index) + (weg ? spiel[4] : spiel[3]) + inhalt.Substring(da.Index + da.Length)));
            return true;
        }

        static string[] Zu(string ordner)
        {
            return Array.Find(Spiele, s => File.Exists(Path.Combine(ordner, s[0])) && File.Exists(Path.Combine(ordner, s[1])));
        }

        static string Lesen(string pfad)
        {
            using (var datei = new FileStream(pfad, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete))
            using (var leser = new StreamReader(datei, Bytes, false)) return leser.ReadToEnd();
        }

        static bool Gleich(string a, string b)
        {
            return a.Replace('/', '\\').Equals(b.Replace('/', '\\'), StringComparison.OrdinalIgnoreCase);
        }
    }

    static class Startfilme
    {
        const string Weggelegt = ".coldboot", Einstellungen = "autoexec.cfg";
        static readonly Encoding Bytes = Encoding.GetEncoding(28591);

        class Spiel
        {
            public string Exe, Beweis;
            public string Einstellung = "\"DisableMovies\"", Strich = "\"";
            string Satz(string luecke, string wert) { return Einstellung + luecke + Strich + wert + Strich; }
            public string Unsere { get { return Satz("  ", "1") + "\r\n"; } }
            public string Angelegt { get { return Satz("  ", "1"); } }
            public string Umgestellt { get { return Satz("   ", "1"); } }
            public string Aus { get { return Satz(" ", "0"); } }
            public Match Zeile(string inhalt)
            {
                string muster = Strich != "" ? "^[ \\t]*" + Einstellung + "[ \\t]+\"([^\"\\r\\n]*)\"[^\\r\\n]*(\\r?\\n|\\z)"
                    : "^[ \\t]*\"?" + Einstellung + "\"?[ \\t]+\"?([^\" \\t\\r\\n]*)[^\\r\\n]*(\\r?\\n|\\z)";
                return Regex.Match(inhalt, muster, RegexOptions.Multiline | RegexOptions.IgnoreCase);
            }
            public bool Anlegen;
            public bool Leer;
            public string[] Filme;
        }

        const string Risen = @"..\data\extern\videos\", Startbilder = @"splash\config.txt";
        static readonly Regex Bilddauer = new Regex(@"^(time[ \t]+)[0-9]*[1-9][0-9]*", RegexOptions.Multiline);
        static readonly Spiel[] Spiele =
        {
            new Spiel { Exe = "Condemned.exe", Anlegen = true },
            new Spiel { Exe = "FEAR.exe", Anlegen = true }, new Spiel { Exe = "FEARXP.exe", Anlegen = true }, new Spiel { Exe = "FEARXP2.exe", Anlegen = true },
            new Spiel { Exe = "FEAR2.exe", Anlegen = true, Einstellung = "SkipSplashScreens", Strich = "" },
            new Spiel { Exe = "mm.exe", Beweis = @"mm\gameinfo.txt", Leer = true, Filme = new[] { @"mm\media\startupvids.txt" } },
            new Spiel { Exe = "DS.exe", Filme = new[] { "apyr720.avi" } },
            new Spiel { Exe = "Risen.exe", Leer = true, Filme = new[] { Risen + "logo.ini" } },
            new Spiel { Exe = "risen2.exe", Filme = new[] { Risen + "logo_ds.vid", Risen + "logo_pb.vid", Risen + "logo_ubi.vid" } },
            new Spiel { Exe = "Risen3.exe", Filme = new[] { Risen + "logo_ds.wmv", Risen + "logo_pb.wmv" } },
            new Spiel { Exe = "Game.exe", Beweis = @"Dlls\Syberia.dll", Leer = true, Filme = new[] { @"Video\intro_microids.syb", @"Video\ci_preintro.syb" } },
            new Spiel { Exe = "Game.exe", Beweis = "LS3DF.dll", Filme = new[] { "logo1.bik", "logo1.avi", "logo2.bik", "logo2.avi", "Logo3.bik", "intro.bik", "intro.avi" } },
            new Spiel { Exe = "Game.exe", Beweis = @"Dlls\Syberia2.dll", Leer = true, Filme = new[] { @"Video\CI_PreIntro.bik", @"Video\Intro_Microids.bik", Startbilder } },
        };

        static Spiel Zu(string ordner)
        {
            return Array.Find(Spiele, s => File.Exists(Path.Combine(ordner, s.Exe)) && (s.Beweis == null || File.Exists(Path.Combine(ordner, s.Beweis))));
        }

        public static bool Gilt(string ordner) { return Zu(ordner) != null; }

        public static bool Weg(string ordner)
        {
            Spiel spiel = Zu(ordner);
            if (spiel == null) return false;
            if (spiel.Filme == null)
            {
                Match da = spiel.Zeile(Lesen(ordner));
                return da.Success && da.Groups[1].Value == "1";
            }
            return Array.Exists(spiel.Filme, f => File.Exists(Path.Combine(ordner, f) + Weggelegt) && !Da(Path.Combine(ordner, f), spiel.Leer));
        }

        static bool Da(string pfad, bool leer)
        {
            var datei = new FileInfo(pfad);
            if (pfad.EndsWith(Startbilder, StringComparison.Ordinal)) return datei.Exists && Bilddauer.IsMatch(Bytes.GetString(File.ReadAllBytes(pfad)));
            return datei.Exists && !(leer && datei.Length == 0);
        }

        static byte[] Ersatz(string pfad)
        {
            return pfad.EndsWith(Startbilder, StringComparison.Ordinal) ? Bytes.GetBytes(Bilddauer.Replace(Bytes.GetString(File.ReadAllBytes(pfad)), "${1}0")) : new byte[0];
        }

        public static void Stellen(Schritte schritte, string ordner, bool weg)
        {
            Spiel spiel = Zu(ordner);
            if (spiel.Filme == null)
            {
                string pfad = Path.Combine(ordner, Einstellungen), inhalt = Lesen(ordner);
                Match da = spiel.Zeile(inhalt);
                if (spiel.Anlegen && weg && !File.Exists(pfad)) { schritte.Umbenennen(schritte.Schreiben(pfad, Bytes.GetBytes(spiel.Angelegt)), pfad); return; }
                if (spiel.Anlegen && weg && da.Value.StartsWith(spiel.Aus, StringComparison.Ordinal))
                {
                    schritte.Ersetzen(pfad, Bytes.GetBytes(inhalt.Remove(da.Index, spiel.Aus.Length).Insert(da.Index, spiel.Umgestellt)));
                    return;
                }
                if (spiel.Anlegen && !weg && (inhalt == spiel.Angelegt || inhalt.Contains(spiel.Umgestellt))) { Zurueck(schritte, ordner); return; }
                if (weg && !da.Success && File.Exists(pfad)) schritte.Ersetzen(pfad, Bytes.GetBytes(spiel.Unsere + inhalt));
                if (!weg && da.Success && da.Groups[1].Value == "1") schritte.Ersetzen(pfad, Bytes.GetBytes(inhalt.Remove(da.Index, da.Length)));
                return;
            }
            Zurueck(schritte, ordner);
            if (!weg) return;
            foreach (string film in spiel.Filme)
            {
                string pfad = Path.Combine(ordner, film);
                if (!Da(pfad, spiel.Leer)) continue;
                string leer = spiel.Leer ? schritte.Schreiben(pfad, Ersatz(pfad)) : null;
                schritte.Umbenennen(pfad, pfad + Weggelegt);
                if (leer != null) schritte.Umbenennen(leer, pfad);
            }
        }

        public static void Zurueck(Schritte schritte, string ordner)
        {
            Spiel spiel = Zu(ordner);
            if (spiel == null) return;
            if (spiel.Filme == null)
            {
                string inhalt = Lesen(ordner);
                if (spiel.Anlegen && inhalt == spiel.Angelegt) { schritte.Weglegen(Path.Combine(ordner, Einstellungen)); return; }
                if (spiel.Anlegen && inhalt.Contains(spiel.Umgestellt)) { schritte.Ersetzen(Path.Combine(ordner, Einstellungen), Bytes.GetBytes(inhalt.Replace(spiel.Umgestellt, spiel.Aus))); return; }
                int stelle = inhalt.IndexOf(spiel.Unsere, StringComparison.Ordinal);
                if (stelle >= 0) schritte.Ersetzen(Path.Combine(ordner, Einstellungen), Bytes.GetBytes(inhalt.Remove(stelle, spiel.Unsere.Length)));
                return;
            }
            foreach (string film in spiel.Filme)
            {
                string pfad = Path.Combine(ordner, film);
                if (!File.Exists(pfad + Weggelegt)) continue;
                if (Da(pfad, spiel.Leer)) { schritte.Weglegen(pfad + Weggelegt); continue; }
                if (File.Exists(pfad)) schritte.Weglegen(pfad);
                schritte.Umbenennen(pfad + Weggelegt, pfad);
            }
        }

        static string Lesen(string ordner)
        {
            string pfad = Path.Combine(ordner, Einstellungen);
            if (!File.Exists(pfad)) return "";
            using (var datei = new FileStream(pfad, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete))
            using (var leser = new StreamReader(datei, Bytes, false)) return leser.ReadToEnd();
        }
    }

    public static class Breitbild
    {
        public const string Schalter = "BREITBILD", Vorher = "VORHER=", Leer = "00000x00000";
        const string Exe = "hitman2.exe", Ini = "Hitman2.ini";
        static readonly Encoding Bytes = Encoding.GetEncoding(28591);
        static readonly Regex Zeile = new Regex(@"(?<=^[ \t]*Resolution[ \t=]+)([0-9]{1,5})x([0-9]{1,5})(?=[ \t]*\r?$)", RegexOptions.Multiline | RegexOptions.IgnoreCase);

        [DllImport("user32")] static extern int GetSystemMetrics(int was);

        public static Func<int[]> Bildschirm = () => new[] { GetSystemMetrics(0), GetSystemMetrics(1) };

        public static bool Gilt(string ordner)
        {
            return File.Exists(Path.Combine(ordner, Exe)) && File.Exists(Path.Combine(ordner, Ini));
        }

        public static string Eingestellt(string ordner)
        {
            if (!Gilt(ordner)) return null;
            Match da = Zeile.Match(Lesen(ordner));
            return da.Success && Breit(da) ? da.Value : null;
        }

        internal static void Stellen(Schritte schritte, string ordner, List<string> angeschaltet, string aufloesung)
        {
            if (!Gilt(ordner)) return;
            Match da = Zeile.Match(Lesen(ordner));
            bool an = angeschaltet.Remove(Schalter);
            if (!da.Success || an == Breit(da)) return;
            if (an)
            {
                angeschaltet.Add(Schalter);
                angeschaltet.Add(Vorher + Zahl(da, 1).ToString("00000") + "x" + Zahl(da, 2).ToString("00000"));
                Schreiben(schritte, ordner, da, aufloesung ?? VomBildschirm());
            }
            else
            {
                int hoehe = Math.Min(Zahl(da, 2), 1200);
                Schreiben(schritte, ordner, da, hoehe * 4 / 3 + "x" + hoehe);
            }
        }

        internal static void Zurueck(Schritte schritte, string ordner, List<string> inDerDll)
        {
            string vorher = inDerDll.Find(s => s.StartsWith(Vorher, StringComparison.Ordinal));
            if (vorher == null || Eingestellt(ordner) == null) return;
            Match da = Zeile.Match(Lesen(ordner));
            Schreiben(schritte, ordner, da, Regex.Replace(vorher.Substring(Vorher.Length), "0*([0-9]+)x0*([0-9]+)", "$1x$2"));
        }

        static string VomBildschirm()
        {
            int[] b = Bildschirm();
            return b[0] + "x" + (b[0] * 3 > b[1] * 4 ? b[1] : b[0] * 9 / 16);
        }

        static int Zahl(Match da, int welche) { return int.Parse(da.Groups[welche].Value); }
        static bool Breit(Match da) { return Zahl(da, 1) * 3 > Zahl(da, 2) * 4; }

        static void Schreiben(Schritte schritte, string ordner, Match da, string neu)
        {
            string inhalt = Lesen(ordner);
            schritte.Ersetzen(Path.Combine(ordner, Ini), Bytes.GetBytes(inhalt.Substring(0, da.Index) + neu + inhalt.Substring(da.Index + da.Length)));
        }

        static string Lesen(string ordner)
        {
            using (var datei = new FileStream(Path.Combine(ordner, Ini), FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete))
            using (var leser = new StreamReader(datei, Bytes, false)) return leser.ReadToEnd();
        }
    }

    public class Kern
    {
        public static readonly string[] Dlls = { "ddraw.dll", "d3d9.dll" };

        static readonly string[] Unsere = { "ddraw.dll", "d3d9.dll", "dxgi.dll" };

        public const string CncDll = "dxwnd_cnc.dll";

        public const Modus AbWerk = Modus.Vollbild;

        public const string D3d8Dll = "d3d8.dll";

        static readonly string[] Begleiter = { CncDll, D3d8Dll, Direct3D7.Dll };

        internal static string LaeuftNoch
        {
            get { return Sprache.T("Das Spiel läuft noch. Bitte erst beenden und dann noch mal versuchen.", "The game is still running. Please close it first, then try again."); }
        }

        readonly Dictionary<string, byte[]> inhalte;
        readonly Dictionary<string, byte[]> ausgepackt = new Dictionary<string, byte[]>();
        readonly string ini;

        public Kern(Dictionary<string, byte[]> dlls, string ini)
        {
            inhalte = new Dictionary<string, byte[]>(dlls);
            inhalte[D3d8Dll] = dlls["d3d8to9.dll"];
            this.ini = ini;
        }

        public static Kern AusProgramm()
        {
            var dlls = new Dictionary<string, byte[]>();
            foreach (string name in Assembly.GetExecutingAssembly().GetManifestResourceNames())
                if (name.EndsWith(".dll", StringComparison.Ordinal) || name == Direct3D7.Paket) dlls[name] = Eingebaut(name);
            return new Kern(dlls, Encoding.UTF8.GetString(Eingebaut("ddraw.ini")));
        }

        static byte[] Eingebaut(string name)
        {
            using (Stream quelle = Assembly.GetExecutingAssembly().GetManifestResourceStream(name))
            using (var ziel = new MemoryStream()) { quelle.CopyTo(ziel); return ziel.ToArray(); }
        }

        byte[] AusPaket(string name)
        {
            lock (ausgepackt)
            {
                if (!ausgepackt.ContainsKey(name))
                    using (var archiv = new ZipArchive(new MemoryStream(inhalte[Direct3D7.Paket])))
                    using (Stream quelle = archiv.GetEntry(name).Open())
                    using (var ziel = new MemoryStream()) { quelle.CopyTo(ziel); ausgepackt[name] = ziel.ToArray(); }
                return ausgepackt[name];
            }
        }

        public Ergebnis Einrichten(string pfad, Modus modus)
        {
            return Einrichten(pfad, modus, null, false);
        }

        public Ergebnis Einrichten(string pfad, Modus modus, string schalter, bool an)
        {
            if (!File.Exists(pfad) || !Path.GetExtension(pfad).Equals(".exe", StringComparison.OrdinalIgnoreCase))
                return new Ergebnis(Ausgang.Abgelehnt, Sprache.T("Das ist kein Spiel. Zieh die EXE-Datei oder die Verknüpfung des Spiels hier rein.",
                    "That isn't a game. Drag the game's EXE file or its shortcut in here."));

            string ordner = Path.GetDirectoryName(Path.GetFullPath(pfad));
            if (Urfassung.Etwas(ordner))
            {
                if (Laeuft(ordner)) return new Ergebnis(Ausgang.Abgelehnt, LaeuftNoch);
                Urfassung.Zurueck(ordner);
            }
            string name = EingerichtetFuer(ordner) ?? Path.GetFileName(pfad);
            bool neben = EchoPatch.Neben(ordner);
            if (neben && modus == Modus.Ohne) modus = EchoPatch.Vorher(Path.Combine(ordner, name)) == Modus.Fenster ? Modus.Fenster : AbWerk;
            if (!neben && EchoPatch.Eingebaut(ordner) != null)
            {
                string rest;
                string[] alte = Eingerichtete(ordner);
                Ergebnis ohne = alte.Length == 0 ? null : Entfernen(ordner, alte, out rest);
                return ohne != null && ohne.Ausgang != Ausgang.Entfernt ? ohne : EchoPatch.Nachstellen(ordner);
            }

            string[] noetig;
            string ablehnung = Erkennung.Ablehnung(Path.Combine(ordner, name), out noetig);
            if (ablehnung != null) return new Ergebnis(Ausgang.Abgelehnt, ablehnung) { Wuenschbar = Erkennung.IstWindowsProgramm(Path.Combine(ordner, name)) };
            if (MehrSpeicher.Noetig(ordner) && MehrSpeicher.Laeuft(ordner)) return new Ergebnis(Ausgang.Abgelehnt, LaeuftNoch);

            string hinweis = "";
            bool ohneSchalter = neben && !EchoPatch.SchalterBleiben(ordner);
            List<string> angeschaltet = ohneSchalter ? new List<string>() : Angeschaltete(ordner);
            if (ohneSchalter) schalter = null;
            else if (neben && ModusVon(ordner) == Modus.Ohne)
            {
                string zweiter = EchoPatch.Schalter(ordner), bisher = Path.Combine(ordner, name);
                if (EchoPatch.IntroVorher(bisher) && !angeschaltet.Contains(Vorspann.Schalter)) angeschaltet.Add(Vorspann.Schalter);
                if (EchoPatch.UiVorher(bisher) && !angeschaltet.Contains(zweiter)) angeschaltet.Add(zweiter);
            }
            string breit = Breitbild.Eingestellt(ordner);
            if (schalter != null) angeschaltet.Remove(schalter);
            if (schalter != null && an) angeschaltet.Add(schalter);
            byte[] schrift = Schrift.Holen(ordner, Path.Combine(ordner, "d3d9.dll"), angeschaltet);
            if (ModusVon(ordner) != Modus.Keiner)
            {
                Ergebnis weg = Entfernen(ordner, Eingerichtete(ordner), out hinweis);
                if (weg.Ausgang != Ausgang.Entfernt) return weg;
            }
            Ergebnis ergebnis = Einrichten(ordner, name, noetig, modus, angeschaltet, breit, schrift, hinweis);
            if (schalter == Breitbild.Schalter && an && Breitbild.Gilt(ordner) && Breitbild.Eingestellt(ordner) == null)
                hinweis = (hinweis + " " + Sprache.T("Breitbild ließ sich nicht einschalten. In den Einstellungen des Spiels fehlt die Auflösung.",
                    "Widescreen couldn't be turned on. The resolution is missing in the game's settings.")).Trim();
            if (schalter == Vorspann.Schalter && an && !Vorspann.MachtDll(ordner) && !Vorspann.Weg(ordner))
                hinweis = (hinweis + " " + (Startfilme.Gilt(ordner)
                    ? Sprache.T("Das Intro ließ sich nicht abschalten. Im Spielordner sieht es anders aus als sonst.", "The intro couldn't be turned off. The game folder isn't what it usually is.")
                    : Sprache.T("Das Intro ließ sich nicht abschalten. In den Einstellungen des Spiels steht etwas anderes als sonst.",
                    "The intro couldn't be turned off. The game's settings aren't what they usually are."))).Trim();
            return schalter == null ? ergebnis : new Ergebnis(ergebnis.Ausgang, hinweis);
        }

        public Ergebnis Entfernen(string pfad)
        {
            string ordner = Path.GetDirectoryName(Path.GetFullPath(pfad));
            string hinweis;
            if (!Directory.Exists(ordner)) return new Ergebnis(Ausgang.Entfernt, Sprache.T("Entfernt. Der Spielordner war schon weg.", "Removed. The game folder was already gone."));
            if (Urfassung.Etwas(ordner))
            {
                if (Laeuft(ordner)) return new Ergebnis(Ausgang.Abgelehnt, LaeuftNoch);
                Urfassung.Zurueck(ordner);
            }
            if (EchoPatch.Gilt(ordner))
            {
                Ergebnis patch = EchoPatch.Entfernen(ordner);
                if (patch.Ausgang != Ausgang.Entfernt || (patch.Text != Entfernt && Eingerichtete(ordner).Length == 0)) return patch;
            }
            return Entfernen(ordner, Eingerichtete(ordner), out hinweis);
        }

        public static Ergebnis PatchEinbauen(string ordner, byte[] zip, string fassung) { return PatchEinbauen(ordner, zip, fassung, null); }

        public static Ergebnis PatchEinbauen(string ordner, byte[] zip, Patchfassung neu) { return PatchEinbauen(ordner, zip, neu.Name, neu.Dazu == null ? null : neu.Dazu.Inhalt); }

        public static Ergebnis PatchEinbauen(string ordner, byte[] zip, string fassung, byte[] sprachen)
        {
            bool erneuert = EchoPatch.Neben(ordner);
            Ergebnis ergebnis = EchoPatch.Einbauen(ordner, zip, fassung, sprachen);
            if (ergebnis.Ausgang != Ausgang.Eingerichtet || erneuert) return ergebnis;
            foreach (string teil in EchoPatch.Ordner(EchoPatch.Haupt(ordner)))
            {
                string hinweis;
                string[] unsere = Eingerichtete(teil);
                if (unsere.Length > 0) Entfernen(teil, unsere, out hinweis);
            }
            return ergebnis;
        }

        static string[] Eingerichtete(string ordner)
        {
            return Array.FindAll(Unsere, name => Vermerk.AusDll(Path.Combine(ordner, name)) != null);
        }

        static string MitSchaltern(string ordner)
        {
            string name = Array.Find(Eingerichtete(ordner), n => n != "ddraw.dll");
            return name == null ? null : Path.Combine(ordner, name);
        }

        public static Modus ModusVon(string ordner)
        {
            if (EchoPatch.Eingebaut(ordner) != null && (!EchoPatch.Neben(ordner) || Eingerichtete(ordner).Length == 0)) return Modus.Ohne;
            if (Eingerichtete(ordner).Length == 0) return Modus.Keiner;
            string mitSchaltern = MitSchaltern(ordner);
            if (mitSchaltern != null)
                return Encoding.GetEncoding(28591).GetString(File.ReadAllBytes(mitSchaltern)).Contains(Schalter + "F") ? Modus.Fenster : Modus.Vollbild;

            string ini = Path.Combine(ordner, "ddraw.ini");
            Match treffer = File.Exists(ini) ? Regex.Match(File.ReadAllText(ini), @"^fullscreen=(\w+)", RegexOptions.Multiline) : Match.Empty;
            return treffer.Groups[1].Value == "false" ? Modus.Fenster : Modus.Vollbild;
        }

        public static readonly string[] Schalternamen = { "BREMSE", "BREITBILD", "ANZEIGEN", "CONTROLLER", "KANTEN", "SICHTWEITE", "GRENZE", Vorspann.Schalter };

        public static bool An(string ordner, string schalter)
        {
            return Angeschaltete(ordner).Contains(schalter);
        }

        static List<string> Angeschaltete(string ordner)
        {
            List<string> liste = InDerDll(ordner);
            if (!Vorspann.MachtDll(ordner)) liste.Remove(Vorspann.Schalter);
            if (Vorspann.Weg(ordner)) liste.Add(Vorspann.Schalter);
            if (KantenAbWerk(ordner)) liste.Add("KANTEN");
            if (GrenzeAbWerk(ordner)) liste.Add("GRENZE");
            if (!Breitbild.Gilt(ordner)) return liste;
            liste.RemoveAll(s => s == Breitbild.Schalter || s.StartsWith(Breitbild.Vorher, StringComparison.Ordinal));
            if (Breitbild.Eingestellt(ordner) != null) liste.Add(Breitbild.Schalter);
            return liste;
        }

        static bool KantenAbWerk(string ordner)
        {
            if (!Direct3D8.IstSyberia2(ordner) && (!Direct3D7.Gilt(ordner) || Direct3D7.IstCodename(ordner))) return false;
            return NochNichtGewaehlt(ordner, "KANTEN");
        }

        static bool GrenzeAbWerk(string ordner)
        {
            return File.Exists(Path.Combine(ordner, "LEGOBatman.exe")) && NochNichtGewaehlt(ordner, "GRENZE");
        }

        static bool NochNichtGewaehlt(string ordner, string schalter)
        {
            string dll = MitSchaltern(ordner);
            return dll == null || !Encoding.GetEncoding(28591).GetString(File.ReadAllBytes(dll)).Contains(Vorsatz + schalter + "=");
        }

        internal static bool IntroVonUns(string ordner) { return InDerDll(ordner).Contains(Vorspann.Schalter); }

        static List<string> InDerDll(string ordner)
        {
            var liste = new List<string>();
            string mitSchaltern = MitSchaltern(ordner);
            if (mitSchaltern == null) return liste;
            string dll = Encoding.GetEncoding(28591).GetString(File.ReadAllBytes(mitSchaltern));
            foreach (string name in Schalternamen)
                if (dll.Contains(Vorsatz + name + "=J")) liste.Add(name);
            Match vorher = Regex.Match(dll, Vorsatz + "(" + Breitbild.Vorher + "[0-9]{5}x[0-9]{5})");
            if (vorher.Success && !vorher.Value.EndsWith(Breitbild.Leer, StringComparison.Ordinal)) liste.Add(vorher.Groups[1].Value);
            return liste;
        }

        public static string EingerichtetFuer(string ordner)
        {
            foreach (string name in Unsere)
            {
                Vermerk vermerk = Vermerk.AusDll(Path.Combine(ordner, name));
                if (vermerk != null && Vorhanden(ordner, vermerk.Exe)) return vermerk.Exe;
            }
            return null;
        }

        public bool Vollstaendig(string pfad)
        {
            string ordner = Path.GetDirectoryName(Path.GetFullPath(pfad));
            Modus modus = ModusVon(ordner);
            if (modus == Modus.Keiner) return false;
            if (modus == Modus.Ohne && EchoPatch.Neben(ordner)) return false;
            if (modus == Modus.Ohne) return Eingerichtete(ordner).Length == 0 && !EchoPatch.Nachzustellen(ordner);

            string[] noetig;
            string exe = Path.Combine(ordner, EingerichtetFuer(ordner) ?? Path.GetFileName(pfad));
            if (Erkennung.Ablehnung(exe, out noetig) != null) return true;
            if (Urfassung.Etwas(ordner)) return false;
            if (MehrSpeicher.Noetig(ordner)) return false;
            List<string> angeschaltet = InDerDll(ordner);
            if (Direct3D8.Gilt(ordner) && !EchoPatch.Neben(ordner) && !IstUnsere(ordner, D3d8Dll, inhalte[D3d8Dll])) return false;
            if (Direct3D7.Gilt(ordner) && (Direct3D7.Noetig(ordner) || Vermerk.AusIni(Path.Combine(ordner, Direct3D7.Ini)) == null
                || !IstUnsere(ordner, Direct3D7.Dll, AusPaket(Direct3D7.Dll)) || !IstUnsere(ordner, Direct3D7.Starter, AusPaket(Direct3D7.Starter)))) return false;
            if (Schrift.Noetig(ordner, angeschaltet) && Schrift.AusDll(Path.Combine(ordner, "d3d9.dll")) == null) return false;
            foreach (string name in noetig)
            {
                if (!IstUnsere(ordner, name, name == "ddraw.dll" ? inhalte[name] : DllFuer(exe, modus, angeschaltet))) return false;
                if (name == "ddraw.dll" && (!IstUnsere(ordner, CncDll, inhalte[CncDll]) || Vermerk.AusIni(Path.Combine(ordner, "ddraw.ini")) == null)) return false;
            }
            return true;
        }

        static bool IstUnsere(string ordner, string name, byte[] inhalt)
        {
            string pfad = Path.Combine(ordner, name);
            if (Vermerk.AusDll(pfad) == null) return false;
            byte[] da = File.ReadAllBytes(pfad);
            if (da.Length < inhalt.Length) return false;
            for (int i = 0; i < inhalt.Length; i++)
                if (da[i] != inhalt[i]) return false;
            return true;
        }

        public static bool Laeuft(string ordner)
        {
            try { return Gesperrt(ordner, MitBegleitern(ordner, Eingerichtete(ordner))); }
            catch (UnauthorizedAccessException) { return false; }
        }

        static List<string> MitBegleitern(string ordner, string[] unsere)
        {
            var alle = new List<string>(unsere);
            alle.AddRange(Array.FindAll(Begleiter, name => Vermerk.AusDll(Path.Combine(ordner, name)) != null));
            return alle;
        }

        static bool Gesperrt(string ordner, List<string> dlls)
        {
            try
            {
                foreach (string name in dlls)
                    using (new FileStream(Path.Combine(ordner, name), FileMode.Open, FileAccess.ReadWrite, FileShare.None)) { }
                return false;
            }
            catch (IOException) { return true; }
        }

        string IniFuer(Modus modus)
        {
            return modus == Modus.Fenster ? Stellen(ini, "\nfullscreen=", "true", "false", "ddraw.ini") : ini;
        }

        const string Vorsatz = "DXWND_ALTERNATIVE_";
        const string Schalter = Vorsatz + "MODUS=";

        byte[] DllFuer(string exe, Modus modus, List<string> angeschaltet)
        {
            Encoding bytes = Encoding.GetEncoding(28591);
            string datei = Spieldateien.Fuer(exe), dll = bytes.GetString(inhalte[datei]);
            if (modus == Modus.Fenster) dll = Stellen(dll, Schalter, "V", "F", datei);
            foreach (string name in angeschaltet)
                dll = name.StartsWith(Breitbild.Vorher, StringComparison.Ordinal) ? Stellen(dll, Vorsatz + Breitbild.Vorher, Breitbild.Leer, name.Substring(Breitbild.Vorher.Length), datei)
                    : Stellen(dll, Vorsatz + name + "=", "N", "J", datei);
            return bytes.GetBytes(dll);
        }

        static string Stellen(string inhalt, string schalter, string von, string auf, string datei)
        {
            int stelle = inhalt.IndexOf(schalter + von, StringComparison.Ordinal);
            if (stelle < 0) throw new InvalidDataException("In der " + datei + " fehlt der Schalter " + schalter.Trim() + von + ".");
            stelle += schalter.Length;
            return inhalt.Substring(0, stelle) + auf + inhalt.Substring(stelle + von.Length);
        }

        Ergebnis Einrichten(string ordner, string exeName, string[] dlls, Modus modus, List<string> angeschaltet, string breit, byte[] schrift, string hinweis)
        {
            bool filme = false, speicher;
            using (var schritte = new Schritte())
            {
                speicher = MehrSpeicher.Anpassen(schritte, ordner);
                bool introWeg = angeschaltet.Contains(Vorspann.Schalter);
                if (!Vorspann.MachtDll(ordner) && !Vorspann.Stellen(schritte, ordner, introWeg)) angeschaltet.Remove(Vorspann.Schalter);
                Breitbild.Stellen(schritte, ordner, angeschaltet, breit);
                if (Array.IndexOf(dlls, "ddraw.dll") >= 0) filme = Spieleinstellung.Anpassen(schritte, ordner);
                if (Direct3D8.Gilt(ordner) && !EchoPatch.Neben(ordner)) DllEinrichten(schritte, ordner, exeName, D3d8Dll, inhalte[D3d8Dll]);
                if (Direct3D7.Gilt(ordner)) UebersetzerEinrichten(schritte, ordner, exeName, angeschaltet.Contains("KANTEN"));
                foreach (string name in dlls)
                {
                    if (name == "ddraw.dll") DdrawEinrichten(schritte, ordner, exeName, IniFuer(modus));
                    else
                    {
                        byte[] dll = DllFuer(Path.Combine(ordner, exeName), modus, angeschaltet);
                        DllEinrichten(schritte, ordner, exeName, name, schrift == null ? dll : Schrift.Anhaengen(dll, schrift));
                    }
                }
                schritte.Fertig();
            }

            var texte = new List<string>();
            if (filme) texte.Add(Sprache.T("Die Filme im Spiel hätten falsche Farben, das ist gleich mit behoben.", "The videos in the game would have had wrong colors, that's fixed as well."));
            if (speicher && DarkMessiah.Exe(ordner) != null) texte.Add(Sprache.T("Das Spiel stürzt sonst oft beim Laden ab, das ist gleich mit behoben.", "The game would often crash while loading, that's fixed as well."));
            if (hinweis != "") texte.Add(hinweis);
            return new Ergebnis(Ausgang.Eingerichtet, string.Join(" ", texte.ToArray()));
        }

        public static string Entfernt
        {
            get { return Sprache.T("Entfernt. Im Spielordner ist alles wie vorher.", "Removed. The game folder is back to how it was before."); }
        }

        static void DllEinrichten(Schritte schritte, string ordner, string exeName, string name, byte[] inhalt)
        {
            string pfad = Path.Combine(ordner, name);
            Vermerk alt = Vermerk.AusDll(pfad);
            var neu = new Vermerk { Exe = exeName };
            bool sichern = alt == null && File.Exists(pfad);
            if (sichern) neu.DllSicherung = FreierName(pfad);
            else if (alt != null && Vorhanden(ordner, alt.DllSicherung)) neu.DllSicherung = alt.DllSicherung;

            string temp = schritte.Schreiben(pfad, neu.AnDll(inhalt));
            if (sichern) schritte.Umbenennen(pfad, Path.Combine(ordner, neu.DllSicherung));
            else if (alt != null) schritte.Weglegen(pfad);
            schritte.Umbenennen(temp, pfad);
        }

        void UebersetzerEinrichten(Schritte schritte, string ordner, string exeName, bool kanten)
        {
            string iniPfad = Path.Combine(ordner, Direct3D7.Ini), ini = Encoding.UTF8.GetString(AusPaket(Direct3D7.Ini));
            foreach (string an in new[] { "Dd7to9=1", "DisableLogging=1", "AntiAliasing=" + (kanten ? 8 : 0) })
            {
                string[] teile = an.Split('=');
                if (!Regex.IsMatch(ini, "^" + teile[0] + @"[ \t]*=", RegexOptions.Multiline)) throw new InvalidDataException("In der " + Direct3D7.Ini + " fehlt " + teile[0] + ".");
                ini = Regex.Replace(ini, "^(" + teile[0] + @"[ \t]*=[ \t]*)[0-9]+", "${1}" + teile[1], RegexOptions.Multiline);
            }

            Vermerk alt = Vermerk.AusIni(iniPfad);
            var neu = new Vermerk { Exe = exeName };
            bool sichern = alt == null && File.Exists(iniPfad);
            if (sichern) neu.IniSicherung = FreierName(iniPfad);
            else if (alt != null && Vorhanden(ordner, alt.IniSicherung)) neu.IniSicherung = alt.IniSicherung;

            Direct3D7.Anpassen(schritte, ordner);
            string temp = schritte.Schreiben(iniPfad, neu.AnIni(ini));
            if (sichern) schritte.Umbenennen(iniPfad, Path.Combine(ordner, neu.IniSicherung));
            else if (alt != null) schritte.Weglegen(iniPfad);
            schritte.Umbenennen(temp, iniPfad);
            DllEinrichten(schritte, ordner, exeName, Direct3D7.Dll, AusPaket(Direct3D7.Dll));
            DllEinrichten(schritte, ordner, exeName, Direct3D7.Starter, AusPaket(Direct3D7.Starter));
        }

        void DdrawEinrichten(Schritte schritte, string ordner, string exeName, string ini)
        {
            string dllPfad = Path.Combine(ordner, "ddraw.dll");
            string iniPfad = Path.Combine(ordner, "ddraw.ini");
            Vermerk alt = Vermerk.AusIni(iniPfad);
            var neu = new Vermerk { Exe = exeName };

            bool dllSichern = File.Exists(dllPfad);
            if (dllSichern) neu.DllSicherung = FreierName(dllPfad);
            else if (alt != null && Vorhanden(ordner, alt.DllSicherung)) neu.DllSicherung = alt.DllSicherung;

            bool iniSichern = alt == null && File.Exists(iniPfad);
            if (iniSichern) neu.IniSicherung = FreierName(iniPfad);
            else if (alt != null && Vorhanden(ordner, alt.IniSicherung)) neu.IniSicherung = alt.IniSicherung;

            string dllNeu = schritte.Schreiben(dllPfad, neu.AnDll(inhalte["ddraw.dll"]));
            string iniNeu = schritte.Schreiben(iniPfad, neu.AnIni(ini));

            if (iniSichern) schritte.Umbenennen(iniPfad, Path.Combine(ordner, neu.IniSicherung));
            else if (alt != null) schritte.Weglegen(iniPfad);
            schritte.Umbenennen(iniNeu, iniPfad);
            DllEinrichten(schritte, ordner, exeName, CncDll, inhalte[CncDll]);

            if (dllSichern) schritte.Umbenennen(dllPfad, Path.Combine(ordner, neu.DllSicherung));
            schritte.Umbenennen(dllNeu, dllPfad);
        }

        static Ergebnis Entfernen(string ordner, string[] unsere, out string hinweis)
        {
            hinweis = "";
            string ddrawPfad = Path.Combine(ordner, "ddraw.dll");
            string iniPfad = Path.Combine(ordner, "ddraw.ini");
            var fehlend = new List<string>();
            List<string> alle = MitBegleitern(ordner, unsere);
            List<string> vonUns = InDerDll(ordner);

            if (Gesperrt(ordner, alle))
                return new Ergebnis(Ausgang.Abgelehnt, LaeuftNoch);

            using (var schritte = new Schritte())
            {
                Vermerk ini = Vermerk.AusIni(iniPfad);
                Vermerk ddraw = Vermerk.AusDll(ddrawPfad) ?? ini;
                if (ini != null) schritte.Weglegen(iniPfad);
                if (ddraw != null && !File.Exists(iniPfad)) Zurueckholen(schritte, ordner, ddraw.IniSicherung, iniPfad, fehlend);

                string dxIni = Path.Combine(ordner, Direct3D7.Ini);
                Vermerk dx = Vermerk.AusIni(dxIni);
                if (dx != null)
                {
                    schritte.Weglegen(dxIni);
                    Zurueckholen(schritte, ordner, dx.IniSicherung, dxIni, fehlend);
                }

                foreach (string name in alle)
                {
                    string pfad = Path.Combine(ordner, name);
                    string sicherung = Vermerk.AusDll(pfad).DllSicherung;
                    schritte.Weglegen(pfad);
                    Zurueckholen(schritte, ordner, sicherung, pfad, fehlend);
                }

                if (Array.IndexOf(unsere, "ddraw.dll") < 0 && ini != null && !File.Exists(ddrawPfad))
                    Zurueckholen(schritte, ordner, ini.DllSicherung, ddrawPfad, fehlend);
                Spieleinstellung.Zurueck(schritte, ordner);
                if (vonUns.Contains(Vorspann.Schalter)) Vorspann.Stellen(schritte, ordner, false);
                Startfilme.Zurueck(schritte, ordner);
                Breitbild.Zurueck(schritte, ordner, vonUns);
                MehrSpeicher.Zurueck(schritte, ordner);
                RisenMaus.Zurueck(schritte, ordner);
                Direct3D7.Zurueck(schritte, ordner);
                schritte.Fertig();
            }

            if (fehlend.Count > 0) hinweis = Sprache.T("Die gesicherte Originaldatei war nicht mehr da: ", "The backup of the original file was gone: ") + string.Join(", ", fehlend.ToArray());
            return new Ergebnis(Ausgang.Entfernt, hinweis == "" ? Entfernt : Sprache.T("Entfernt. ", "Removed. ") + hinweis);
        }

        static void Zurueckholen(Schritte schritte, string ordner, string sicherung, string ziel, List<string> fehlend)
        {
            if (sicherung == "") return;
            if (Vorhanden(ordner, sicherung)) schritte.Umbenennen(Path.Combine(ordner, sicherung), ziel);
            else fehlend.Add(sicherung);
        }

        static bool Vorhanden(string ordner, string name)
        {
            return name != "" && File.Exists(Path.Combine(ordner, name));
        }

        internal static string FreierName(string pfad)
        {
            string name = pfad + ".bak";
            for (int i = 2; File.Exists(name) || Directory.Exists(name); i++) name = pfad + ".bak" + i;
            return Path.GetFileName(name);
        }
    }

    class Schritte : IDisposable
    {
        readonly Stack<KeyValuePair<string, string>> umbenannt = new Stack<KeyValuePair<string, string>>();
        readonly List<string> temporaer = new List<string>(), angelegt = new List<string>();
        bool fertig;

        static string TempName(string pfad)
        {
            return pfad + "." + Guid.NewGuid().ToString("N") + ".tmp";
        }

        public string Schreiben(string pfad, byte[] inhalt)
        {
            string name = TempName(pfad);
            temporaer.Add(name);
            File.WriteAllBytes(name, inhalt);
            return name;
        }

        public void Umbenennen(string von, string nach)
        {
            Verschieben(von, nach);
            umbenannt.Push(new KeyValuePair<string, string>(von, nach));
        }

        static void Verschieben(string von, string nach)
        {
            if (Directory.Exists(von)) Directory.Move(von, nach);
            else File.Move(von, nach);
        }

        public void OrdnerAnlegen(string pfad)
        {
            Directory.CreateDirectory(pfad);
            angelegt.Add(pfad);
        }

        public void Weglegen(string pfad, string platz = null)
        {
            string name = TempName(platz ?? pfad);
            Umbenennen(pfad, name);
            temporaer.Add(name);
        }

        public void Ersetzen(string pfad, byte[] inhalt, string sicherung = null)
        {
            string temp = Schreiben(pfad, inhalt);
            File.SetAttributes(temp, File.GetAttributes(pfad));
            if (sicherung == null) Weglegen(pfad);
            else Umbenennen(pfad, sicherung);
            Umbenennen(temp, pfad);
        }

        public void Fertig()
        {
            fertig = true;
        }

        public void Dispose()
        {
            if (!fertig)
            {
                while (umbenannt.Count > 0)
                {
                    KeyValuePair<string, string> schritt = umbenannt.Pop();
                    Verschieben(schritt.Value, schritt.Key);
                }
                foreach (string ordner in angelegt)
                    if (Directory.Exists(ordner)) Directory.Delete(ordner, true);
            }

            foreach (string name in temporaer)
            {
                try
                {
                    File.SetAttributes(name, FileAttributes.Normal);
                    File.Delete(name);
                }
                catch (IOException) { }
                catch (UnauthorizedAccessException) { }
            }
        }
    }
}

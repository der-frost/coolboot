using System;
using System.IO;
using System.Text;

namespace DxwndAlternative
{
    public static class Urfassung
    {
        const string Exe = "hitman2.exe", Toene = "streams.wav";
        const string Vorher = ".coldboot", Neu = ".coldboot_neu";
        const string Merker = "DXWND_ALTERNATIVE_TOENE=";
        const int Ziffern = 12;
        static readonly Encoding Bytes = Encoding.GetEncoding(28591);

        static readonly string[][] Missionen =
        {
            new[] { "C6-1", @"\3rd_Assassin\Attacking\1.wav" },
            new[] { "C6-2", @"\First_Floor\Refused_Admission\5.wav" },
            new[] { "C6-3", @"\People_Being_Attacked\3.wav" },
        };

        static string Mission(string ordner, string[] mission) { return Path.Combine(ordner, "Scenes", mission[0]); }
        static string Haupt(string mission) { return Path.Combine(mission, Path.GetFileName(mission).Split('.')[0] + "__MAIN.WHD"); }

        static bool Unzensiert(string ordner, string[] mission)
        {
            return Bytes.GetString(Lesen(Haupt(Mission(ordner, mission)))).IndexOf(mission[1] + "\0", StringComparison.OrdinalIgnoreCase) >= 0;
        }

        public static bool Etwas(string ordner)
        {
            return File.Exists(Path.Combine(ordner, Exe))
                && (Array.Exists(Missionen, m => Directory.Exists(Mission(ordner, m) + Vorher) || Directory.Exists(Mission(ordner, m) + Neu)) || LaengeVorher(ordner) > 0);
        }

        internal static void Zurueck(string ordner)
        {
            if (!Etwas(ordner)) return;
            foreach (string[] mission in Missionen)
            {
                string pfad = Mission(ordner, mission), vorher = pfad + Vorher, neu = pfad + Neu;
                Loeschen(neu);
                if (!Directory.Exists(vorher)) continue;
                if (Directory.Exists(pfad))
                {
                    if (File.Exists(Haupt(pfad)) && !Unzensiert(ordner, mission) && Directory.GetFiles(pfad).Length >= Directory.GetFiles(vorher).Length)
                    {
                        Loeschen(vorher);
                        continue;
                    }
                    Directory.Move(pfad, neu);
                }
                Directory.Move(vorher, pfad);
                Loeschen(neu);
            }
            long laenge = LaengeVorher(ordner);
            string toene = Path.Combine(ordner, Toene);
            if (laenge > 0)
                Beschreibbar(toene, delegate { using (var datei = new FileStream(toene, FileMode.Open, FileAccess.ReadWrite, FileShare.None)) datei.SetLength(laenge); });
        }

        static void Loeschen(string ordner)
        {
            if (!Directory.Exists(ordner)) return;
            foreach (string datei in Directory.GetFiles(ordner)) File.SetAttributes(datei, FileAttributes.Normal);
            Directory.Delete(ordner, true);
        }

        static void Beschreibbar(string pfad, Action tun)
        {
            FileAttributes wie = File.GetAttributes(pfad);
            if ((wie & FileAttributes.ReadOnly) != 0) File.SetAttributes(pfad, wie & ~FileAttributes.ReadOnly);
            try { tun(); }
            finally { if ((wie & FileAttributes.ReadOnly) != 0) File.SetAttributes(pfad, wie); }
        }

        static long LaengeVorher(string ordner)
        {
            string pfad = Path.Combine(ordner, Toene);
            if (!File.Exists(pfad)) return 0;
            using (var datei = new FileStream(pfad, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete))
            {
                byte[] merker = new byte[Merker.Length + Ziffern];
                if (datei.Length <= merker.Length) return 0;
                datei.Position = datei.Length - merker.Length;
                Fuellen(datei, merker);
                string text = Bytes.GetString(merker);
                long laenge;
                return text.StartsWith(Merker, StringComparison.Ordinal) && long.TryParse(text.Substring(Merker.Length), out laenge) && laenge <= datei.Length - merker.Length ? laenge : 0;
            }
        }

        static byte[] Lesen(string pfad)
        {
            using (var datei = new FileStream(pfad, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete))
            {
                byte[] inhalt = new byte[datei.Length];
                Fuellen(datei, inhalt);
                return inhalt;
            }
        }

        static void Fuellen(Stream von, byte[] ziel)
        {
            for (int da = 0, n; da < ziel.Length; da += n)
                if ((n = von.Read(ziel, da, ziel.Length - da)) == 0) throw new EndOfStreamException();
        }
    }
}

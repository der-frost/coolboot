using System.ComponentModel;
using System.Diagnostics;
using System.IO;

namespace DxwndAlternative
{
    public static class Spielstart
    {
        public static ProcessStartInfo Auftrag(Eintrag spiel, bool mitSteam)
        {
            string nummer = mitSteam && spiel.Angaben == "" ? Steam.NummerZu(spiel.Exe) : null;
            if (nummer != null && !Steam.StartetDanebenVorbei(spiel.Exe, nummer, null)) return new ProcessStartInfo("steam://rungameid/" + nummer);

            string ordner = Directory.Exists(spiel.Startordner) ? spiel.Startordner : Path.GetDirectoryName(spiel.Exe);
            return new ProcessStartInfo(spiel.Exe, spiel.Angaben) { WorkingDirectory = ordner };
        }

        public static string Starten(Eintrag spiel)
        {
            ProcessStartInfo auftrag = Auftrag(spiel, true);
            bool ueberSteam = auftrag.FileName != spiel.Exe;
            if (ueberSteam && !Steam.Eingerichtet())
            {
                auftrag = Auftrag(spiel, false);
                ueberSteam = false;
            }
            try
            {
                using (Process.Start(auftrag)) { }
            }
            catch (Win32Exception fehler)
            {
                const int abgebrochen = 1223;
                if (fehler.NativeErrorCode != abgebrochen) throw;
                return Sprache.T("Nicht gestartet.", "Not started.");
            }
            string name = Spieleliste.Anzeigename(spiel.Exe);
            return ueberSteam ? Sprache.T("Steam startet jetzt ", "Steam is now starting ") + name + "." : name + Sprache.T(" wird gestartet.", " is starting.");
        }
    }
}

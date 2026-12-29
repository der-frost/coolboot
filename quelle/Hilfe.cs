using System.Drawing;
using System.Text;
using System.Windows.Forms;

namespace DxwndAlternative
{
    class Infofenster : DunklesFenster
    {
        Infofenster(string titel, string[] abschnitte, bool laeuftEs)
        {
            Text = titel;
            FormBorderStyle = FormBorderStyle.FixedDialog;
            MaximizeBox = MinimizeBox = false;
            AutoSize = true;
            AutoSizeMode = AutoSizeMode.GrowAndShrink;
            Padding = new Padding(S(16));
            StartPosition = FormStartPosition.CenterParent;
            ShowInTaskbar = false;

            var tafel = new TableLayoutPanel { AutoSize = true, AutoSizeMode = AutoSizeMode.GrowAndShrink, ColumnCount = 1, Location = new Point(S(16), S(16)) };
            for (int i = 0; i < abschnitte.Length; i += 2)
            {
                tafel.Controls.Add(new Label { Text = abschnitte[i], AutoSize = true, UseMnemonic = false, Font = new Font(Font, FontStyle.Bold), Margin = new Padding(0, 0, 0, S(6)) });
                tafel.Controls.Add(new Label { Text = abschnitte[i + 1], AutoSize = true, UseMnemonic = false, MaximumSize = new Size(S(420), 0), Margin = new Padding(0, 0, 0, S(18)) });
            }
            var knoepfe = new FlowLayoutPanel { AutoSize = true, Anchor = AnchorStyles.Right, Margin = Padding.Empty };
            if (laeuftEs)
            {
                Knopf(knoepfe, Sprache.T("Läuft", "It works"), DialogResult.Yes);
                Knopf(knoepfe, Sprache.T("Läuft nicht", "It doesn't work"), DialogResult.No);
                CancelButton = Knopf(knoepfe, Sprache.T("Abbrechen", "Cancel"), DialogResult.Cancel);
            }
            else AcceptButton = CancelButton = Knopf(knoepfe, "OK", DialogResult.OK);
            tafel.Controls.Add(knoepfe);
            Controls.Add(tafel);
        }

        static void Zeigen(IWin32Window besitzer, string titel, params string[] abschnitte)
        {
            using (var fenster = new Infofenster(titel, abschnitte, false)) fenster.ShowDialog(besitzer);
        }

        public static DialogResult LaeuftEs(IWin32Window besitzer, string spiel)
        {
            var abschnitte = new[]
            {
                string.Format(Sprache.T("Läuft {0} mit coolboot?", "Does {0} work with coolboot?"), spiel),
                Sprache.T("Öffnet eine fertige Meldung auf GitHub. Abschicken musst du sie dort selbst.",
                    "Opens a ready-made report on GitHub. You submit it there yourself.")
            };
            using (var fenster = new Infofenster(Sprache.T("Spiel melden", "Report game"), abschnitte, true)) return fenster.ShowDialog(besitzer);
        }

        public static void Hinweis(IWin32Window besitzer)
        {
            Zeigen(besitzer, Sprache.T("Gut zu wissen", "Good to know"),
                Sprache.T("Du musst deine Spiele nicht hier starten", "You don't have to start your games here"),
                Sprache.T("Ist ein Spiel einmal eingerichtet, kannst du es starten, wie du möchtest: über Steam, über eine Verknüpfung oder direkt im Spielordner. "
                        + "Es läuft immer so, wie du es hier eingestellt hast. coolboot muss dabei nicht offen sein.",
                    "Once a game is set up, you can start it any way you like: through Steam, from a shortcut or right from the game folder. "
                        + "It always runs the way you set it here. coolboot doesn't have to be open."));
        }
    }
}

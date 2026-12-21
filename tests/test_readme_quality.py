from pathlib import Path
import unittest
ROOT = Path(__file__).resolve().parents[1]
class ReadmeQuality(unittest.TestCase):
    def test_embedded_readme_is_user_facing(self):
        h=(ROOT/'src/Header.inc').read_text(encoding='utf-8')
        text=h.split('// ==WindhawkModReadme==\n/*\n',1)[1].split('*/\n// ==/WindhawkModReadme==',1)[0]
        for required in ('## What you get','## Get started','## Make it yours','## Good to know','## Português (Brasil)','256','Windows still decides','4,096','UTF-16','CoverTabby'):
            self.assertIn(required,text)
        for detail in ('Wh_Mod','SPDX','XAML Diagnostics','TVPRO READY','symbol cache','build.py','manifest','NOT_RUN'):
            self.assertNotIn(detail,text)
    def test_bilingual_manual_explains_scope_and_limits(self):
        for file in ('README.md','README.pt-BR.md'):
            t=(ROOT/file).read_text(encoding='utf-8')
            for term in ('Taskbar Styler','CoverTabby','Windows','Win+Tab','256','UTF-16','Alt+Tab'):
                self.assertIn(term,t)
        h=(ROOT/'src/Header.inc').read_text(encoding='utf-8')
        en=(ROOT/'README.md').read_text(encoding='utf-8').split('\n## Install locally',1)[0]
        pt=(ROOT/'README.pt-BR.md').read_text(encoding='utf-8').split('\n## Instalação local',1)[0].split('\n\n',1)[1].replace('\n## ','\n### ')
        def strip_comparison(text):
            import re
            text = re.sub(r'\n+!\[Real Task View (?:before / Antes|after / Depois)\]\([^\n]+\)', '', text)
            return re.sub(r'\n+!\[Before and after / Antes e depois — illustrative comparison\]\([^\n]+\)\n+(?:Illustrative comparison[^\n]+\n+)?(?:Comparação ilustrativa[^\n]+\n+)?', '\n\n', text)
        heading, body = en.split("\n\n", 1)
        self.assertIn(heading, h); self.assertIn(strip_comparison(body), strip_comparison(h)); self.assertIn(strip_comparison(pt),strip_comparison(h))
        self.assertIn("Illustrative comparison based on screenshots, with AI-assisted visual presentation; not an unmodified screenshot.", h)
        self.assertEqual(h.count("Better%20Virtual%20Desktop%20Names%20Comparison%20%28official%20image%29.png"),1)
        self.assertIn("Comparação ilustrativa baseada em capturas de tela", h)
        # Mod README keeps ONLY the official comparison image; PR description holds all 3 images
        self.assertNotIn("TaskView_Before_original.webp", h)
        self.assertNotIn("TaskView_After_original.webp", h)
        pr=(ROOT/'docs/PR_DESCRIPTION_TEMPLATE.md').read_text(encoding='utf-8')
        before = "![Real Task View before / Antes](https://raw.githubusercontent.com/GabriielEger/better-virtual-desktop-names/main/TaskView_Before_original.webp)"
        after = "![Real Task View after / Depois](https://raw.githubusercontent.com/GabriielEger/better-virtual-desktop-names/main/TaskView_After_original.webp)"
        self.assertEqual(pr.count(before), 1)
        self.assertEqual(pr.count(after), 1)
        self.assertEqual(pr.count("Better%20Virtual%20Desktop%20Names%20Comparison%20%28official%20image%29.png"), 1)
        for text in (h,en,pt):
            self.assertIn("Task View Customizer", text)
    def test_technical_diagnostics_are_separated(self):
        op=(ROOT/'docs/OPERATIONAL_LIMITS.md').read_text(encoding='utf-8')
        ref=(ROOT/'docs/SETTINGS_REFERENCE.pt-BR.md').read_text(encoding='utf-8')
        pt=(ROOT/'README.pt-BR.md').read_text(encoding='utf-8')
        self.assertIn('TVPRO WAITING',op); self.assertIn('WeakTarget',op)
        self.assertIn('OPERATIONAL_LIMITS.md',ref); self.assertNotIn('TVPRO WAITING',pt)
        self.assertIn('| Permitir nomes mais longos | Sim |',ref)
    def test_public_metadata_and_identity(self):
        h=(ROOT/'src/Header.inc').read_text(encoding='utf-8')
        self.assertIn('// @id              task-view-desktop-name-fixes',h)
        self.assertIn('// @name            Better Virtual Desktop Names',h)
        self.assertIn('longer names, and smooth desktop-row scrolling from anywhere',h)
        self.assertIn('nomes mais longos e rolagem suave da faixa de desktops em qualquer ponto',h)
        self.assertIn('3.0.11',h)
if __name__=='__main__': unittest.main()

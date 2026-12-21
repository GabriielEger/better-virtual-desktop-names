#!/usr/bin/env python3
"""Prepare only the Windhawk single-file submission. Does not publish or access network."""
from pathlib import Path
import argparse, hashlib, re, sys
import unicodedata
from urllib.parse import urlsplit
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from build import assemble
from tools.verify_release import verify, verify_source

ID = 'task-view-desktop-name-fixes'


def validate_screenshot(url: str) -> str:
    # Offline validation only: the author must check the URL and the actual image.
    if not url or any(ch.isspace() or ch in '()<>\\' or unicodedata.category(ch).startswith('C') for ch in url):
        raise ValueError('Provide a direct, public HTTPS image URL without whitespace or Markdown delimiters.')
    parsed = urlsplit(url)
    if (parsed.scheme != 'https' or parsed.netloc not in {'i.imgur.com', 'raw.githubusercontent.com'}
            or parsed.query or parsed.fragment or not re.search(r'\.(?:png|jpe?g|gif|webp)$', parsed.path, re.I)):
        raise ValueError('Use a direct HTTPS PNG/JPG/GIF/WebP on i.imgur.com or raw.githubusercontent.com.')
    if '/*' in url or '*/' in url:
        raise ValueError('URL cannot contain C++ comment delimiters.')
    return url


AUTHOR = 'Gabriel Eger'
GITHUB_USER = 'GabriielEger'
REAL_IMAGE_ALT = 'Real Task View screenshot / Captura real do Task View'
BEFORE_ALT = 'Real Task View before / Antes'
AFTER_ALT = 'Real Task View after / Depois'
ART_ALT = 'Before and after / Antes e depois — illustrative comparison'
ART_DISCLOSURE = 'Illustrative comparison based on screenshots, with AI-assisted visual presentation; not an unmodified screenshot.'
ART_URL = 'https://raw.githubusercontent.com/GabriielEger/better-virtual-desktop-names/main/Better%20Virtual%20Desktop%20Names%20Comparison%20%28official%20image%29.png'


def render(source: str, github_user: str, author: str | None = None, screenshot_url: str | None = None, *, allow_illustrative_draft: bool = False, screenshot_after_url: str | None = None) -> str:
    """Validate a reviewed canonical source, never create a divergent variant."""
    if github_user != GITHUB_USER or author != AUTHOR:
        raise ValueError('Identity must match the owner-confirmed author and GitHub login.')
    if source.count('// ==WindhawkMod==') != 1 or source.count('// ==/WindhawkMod==') != 1:
        raise ValueError('Invalid metadata delimiters.')
    for field, value in (('id', ID), ('author', AUTHOR), ('github', 'https://github.com/'+GITHUB_USER), ('license', 'GPL-3.0-only')):
        if re.findall(r'^// @'+field+r'[ \t]+([^\n]+)$', source, re.M) != [value]:
            raise ValueError(f'Unexpected or duplicate metadata: {field}')
    url = validate_screenshot(screenshot_url)
    start, end = '// ==WindhawkModReadme==', '// ==/WindhawkModReadme=='
    if source.count(start) != 1 or source.count(end) != 1:
        raise ValueError('Invalid README delimiters.')
    readme = source.split(start, 1)[1].split(end, 1)[0]
    if url == ART_URL:
        if screenshot_after_url or not allow_illustrative_draft:
            raise ValueError('Illustrative artwork is not a real screenshot; explicit draft-only acknowledgment required.')
        if readme.count(f'![{ART_ALT}]({ART_URL})') != 1 or readme.count(ART_DISCLOSURE) != 1:
            raise ValueError('Illustrative draft requires the canonical image and explicit disclosure.')
    else:
        if screenshot_after_url:
            after = validate_screenshot(screenshot_after_url)
            if after in (url, ART_URL):
                raise ValueError('Before and after must be two distinct real screenshots.')
            markers = [f'![{BEFORE_ALT}]({url})', f'![{AFTER_ALT}]({after})']
        else:
            markers = [f'![{REAL_IMAGE_ALT}]({url})']
        if any(readme.count(marker) != 1 for marker in markers):
            raise ValueError('First add the real screenshot to src/Header.inc, rebuild and refresh the manifest; export must be identical to both editions.')
        if [readme.index(m) for m in markers] != sorted(readme.index(m) for m in markers):
            raise ValueError('Before must precede after.')
        if ART_URL in readme:
            art = f'![{ART_ALT}]({ART_URL})'
            if (readme.count(art) != 1 or readme.count(ART_DISCLOSURE) != 1 or
                readme.index(markers[-1]) > readme.index(art)):
                raise ValueError('Illustrative artwork must be disclosed and follow the real screenshot.')
    return source

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--github-user', required=True, help='Actual submitting account')
    p.add_argument('--author', required=True, help='Confirmed public name of the actual submitting author')
    p.add_argument('--screenshot-url', required=True, help='Direct public URL of a real sanitized screenshot/GIF of this version')
    p.add_argument('--screenshot-after-url', help='Optional distinct after screenshot; when set, --screenshot-url is the before image')
    p.add_argument('--allow-illustrative-draft', action='store_true', help='Explicit owner decision: export disclosed illustration for draft review only; R4 remains open')
    p.add_argument('--out', required=True, type=Path, help='New output directory (not the package or an existing repository)')
    p.add_argument('--confirm-license', action='store_true', help='Confirm reviewed provenance and GPL-3.0-only distribution rights')
    a = p.parse_args()
    if not a.confirm_license: p.error('Review provenance and explicitly confirm the license.')
    try:
        verify(ROOT)
        verify_source(ROOT)
        source = assemble(ROOT/'src')
        output = render(source, a.github_user, a.author, a.screenshot_url, allow_illustrative_draft=a.allow_illustrative_draft, screenshot_after_url=a.screenshot_after_url)
        # Everything from the settings block onward must remain byte-for-byte
        # identical, including the runtime and all configured defaults.
        marker = '// ==WindhawkModSettings=='
        if source.count(marker) != 1 or output.count(marker) != 1 or source.split(marker, 1)[1] != output.split(marker, 1)[1]:
            raise ValueError('Submission changed settings or executable source')
    except (ValueError, OSError) as exc:
        p.error(str(exc))
    resolved_out = a.out.resolve()
    if resolved_out == ROOT or ROOT in resolved_out.parents:
        p.error('Output must be outside the project directory.')
    path = a.out / 'mods' / (ID+'.wh.cpp')
    try:
        a.out.mkdir(parents=True, exist_ok=False)
        path.parent.mkdir()
        with path.open('x', encoding='utf-8', newline='\n') as f:
            f.write(output)
    except OSError as exc:
        p.error(f'Output creation failed (existing directories are never overwritten): {exc}')
    print(path)
    print('SHA256:', hashlib.sha256(path.read_bytes()).hexdigest())
    print('Byte-identical export. R4 OPEN: illustrative draft only; obtain reviewer acceptance.' if a.screenshot_url == ART_URL else 'Byte-identical export. Verify real screenshot, actual Windows evidence and PR template before submission.')
if __name__ == '__main__': main()

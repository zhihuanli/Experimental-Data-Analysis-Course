"""Use the course's JSROOT bundle in HTML, leaving notebook outputs intact."""
import os
from pathlib import Path

BUNDLE = Path('assets/jsroot/7.11.0/build/jsroot.js')


def web_plot_script(script):
    """Replace the Jupyter loader only. Keep execCode and the canvas data verbatim."""
    if 'function process_root_plot_' not in script:
        return script
    before, start, rest = script.partition("      const servers = ['/static/',")
    _, end, after = rest.partition("         loadJsroot();\n      }")
    if not start or not end or not after.startswith('\n   }\n   process_root_plot_'):
        raise ValueError('Unrecognized ROOT notebook loader. Check the JSROOT version.')
    return (before + "      document.addEventListener('DOMContentLoaded', "
            "() => execCode(window.JSROOT), {once: true});" + after)


def use_course_jsroot(soup, path, root):
    """Load JSROOT once per page, before the DOMContentLoaded callbacks."""
    plots = soup.select('[id^="root_plot_"]')
    if not plots:
        return
    bundle = root / BUNDLE
    if not bundle.is_file():
        raise FileNotFoundError(bundle)
    loader = soup.head.select_one('script[src*="/require.js/"]')
    if loader is None:
        raise ValueError('Expected the nbconvert RequireJS script in the page header.')
    loader['src'] = Path(os.path.relpath(bundle, path.parent)).as_posix()
    loader['defer'] = ''
    for plot in plots:
        script = plot.find_next_sibling('script')
        if not script or 'process_' + plot['id'] not in script.get_text():
            raise ValueError('Missing ROOT drawing script for ' + plot['id'])
        script.string = web_plot_script(script.get_text())

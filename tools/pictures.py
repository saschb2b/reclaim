"""Finds pictures on the web and lays them on one numbered sheet, so that one looks before one draws, builds or judges.
Needs Pillow, and ffmpeg for a film.

What each source is good for, how one chooses, and what never happens with these pictures: .claude/skills/find-references/SKILL.md"""
import html
import json
import re
import shutil
import subprocess
import sys
import time
import urllib.error
import urllib.parse
import urllib.request
from concurrent.futures import ThreadPoolExecutor
from io import BytesIO
from pathlib import Path
from typing import NamedTuple

NAME = 'reference-viewer/1.0'  # no project, no person, and never the name of a browser
BY_HAND = 2021  # newer drawings and models are often generated, and those do not show how a thing is made
# What nobody here looks for. The feed of the drawings does not mark it as for adults
UNFIT = r'\b(?:bondage|bound|tied|gagged|kidnap\w*|hostage|damsel|captive|fetish|kink\w*|feet|tickl\w+|giantess|vore|latex|lingerie|bikini|pin-?up|nude|naked|sexy|nsfw|hentai)\b'
MOST, COLUMNS, CELL, DAYS = 30, 5, (400, 300), 30
LETTERS = Path(__file__).resolve().parents[1] / 'game/interface/FiraSansCondensed.ttf'
PICTURE = r'\.(?:jpe?g|png|webp|gif)'
# What iNaturalist knows of an animal or a plant besides its name: the kind of note, and its value
STATES = {'young': (1, 8), 'egg': (1, 7), 'larva': (1, 6), 'track': (22, 26), 'feather': (22, 23),
          'flower': (12, 13), 'seed': (12, 14), 'bud': (12, 15), 'autumn': (36, 39), 'bare': (36, 40)}


class Found(NamedTuple):
    title: str
    small: str  # for the sheet
    large: str  # for a close look
    page: str   # where it stands, for the notes


class Refused(Exception):
    """A source does not want to answer a program. Nobody here works around that."""


def fetch(address, seconds=25):
    address = urllib.parse.quote(address, safe="%/:=&?~#+!$,;'@()*[]|")
    try:
        with urllib.request.urlopen(urllib.request.Request(address, headers={'User-Agent': NAME}), timeout=seconds) as answer:
            return answer.read()
    except urllib.error.HTTPError as error:
        error.close()
        raise Refused(f'{urllib.parse.urlsplit(address).netloc} answers {error.code}') from None
    except (OSError, ValueError) as error:
        raise Refused(f'{urllib.parse.urlsplit(address).netloc} does not answer: {error}') from None


def text(address):
    return fetch(address).decode('utf-8', 'replace')


def data(address):
    answer = json.loads(text(address))
    if isinstance(answer, dict) and answer.get('error'):
        raise Refused(f"{urllib.parse.urlsplit(address).netloc} says: {answer['error'].get('info', answer['error']) if isinstance(answer['error'], dict) else answer['error']}")
    return answer


def plain(words):
    """Words without tags and signs of HTML, on one line."""
    return ' '.join(html.unescape(re.sub(r'<[^>]+>', ' ', html.unescape(words or ''))).split())


def items_of(feed):
    return re.findall(r'<item>.*?</item>', feed, flags=re.S)


def part(name, item):
    found = re.search(rf'<{name}[^>]*>(.*?)</{name}>', item, flags=re.S)
    return plain(re.sub(r'<!\[CDATA\[(.*?)\]\]>', r'\1', found[1], flags=re.S)) if found else ''


def in_turns(groups):
    """First one of each group, then the second of each, so that one sheet shows many."""
    return [group[at] for at in range(max(map(len, groups), default=0)) for group in groups if at < len(group)]


def evenly(found, most=MOST):
    return found if len(found) <= most else [found[round(at * (len(found) - 1) / (most - 1))] for at in range(most)]


# --- games and films ---

def the_game(words):
    shop = 'https://store.steampowered.com/api'
    hits = data(f'{shop}/storesearch/?term={urllib.parse.quote(words)}&cc=us&l=en')['items']
    if not hits:
        return None
    game = next((hit for hit in hits if hit['name'].lower() == words.lower()), hits[0])
    others = [hit['name'] for hit in hits if hit is not game]
    print(f"The game: {game['name']}" + (f". Others with these words: {', '.join(others[:5])}" if others else ''))
    return {'page': f"https://store.steampowered.com/app/{game['id']}", **data(f"{shop}/appdetails?appids={game['id']}&l=en")[str(game['id'])]['data']}


def games(words):
    game = the_game(words)
    return [Found(game['name'], one['path_thumbnail'], one['path_full'], game['page']) for one in game.get('screenshots', [])] if game else []


def menus(words):
    name = re.sub(r'[^a-z0-9]+', '-', words.lower()).strip('-')
    address = f'https://interfaceingame.com/games/{name}/'
    return [found for found in page(address) if f'/{name}/' in found.small]


def films(words):
    found = [(part('title', item), part('link', item)) for item in items_of(text(f'https://film-grab.com/?s={urllib.parse.quote_plus(words)}&feed=rss2'))]
    if not found:
        return []
    title, address = next((one for one in found if one[0].lower() == words.lower()), found[0])
    print(f'The film: {title}' + (f". Others with these words: {', '.join(name for name, _ in found if name != title)}" if len(found) > 1 else ''))
    stills = dict.fromkeys(still for still in re.findall(rf'https://film-grab\.com/wp-content/uploads/[^"\s<>\\?]+{PICTURE}', text(address)) if not re.search(r'icon|logo|thumb/', still))
    return evenly([Found(title, still, still, address) for still in stills])


# --- what people have drawn ---

def animation(words):
    posts = data(f'https://livlily.blogspot.com/feeds/posts/default?q={urllib.parse.quote_plus(words)}&alt=json&max-results=12')['feed'].get('entry', [])
    groups = []
    for post in posts:
        page = next(link['href'] for link in post['link'] if link['rel'] == 'alternate')
        pairs = re.findall(rf'<a href="([^"]+{PICTURE})"[^>]*>\s*<img[^>]*?src="([^"]+)"', post['content']['$t'], flags=re.I)
        if pairs:
            groups.append([Found(plain(post['title']['$t']), small, large, page) for large, small in pairs])
    return in_turns(groups)


def drawings(words):
    """The feed also finds a word in the long story below a picture. So only those count that name it in their title, the best first."""
    found = {}
    for way in dict.fromkeys(words if more in words else f'{words} {more}'.strip() for more in ('', 'study', 'reference', 'tutorial')):  # one after the other: it shuts out whoever asks much at once
        feed = text(f'https://backend.deviantart.com/rss.xml?type=deviation&q={urllib.parse.quote_plus(way)}')
        found.update({one.page: one for one in by_hand(feed, words)})
    return sorted(found.values(), key=lambda one: named(one.title, words), reverse=True)


def by_hand(feed, words):
    for item in items_of(feed):
        year, picture, title = re.search(r'<pubDate>[^<]*?(\d{4})', item), re.search(r'<media:content url="([^"]+)"[^>]*medium="image"', item), part('title', item)
        unfit = set(re.findall(UNFIT, f"{title} {part('media:description', item)}".lower())) - set(words.lower().split())
        if year and picture and int(year[1]) <= BY_HAND and '<media:rating>nonadult</media:rating>' in item and named(title, words) and not unfit:
            address = html.unescape(picture[1])
            yield Found(f'{year[1]} {title}', address, address, part('link', item))


def named(title, words):
    """How many of the asked words stand in a title, one or several of a thing."""
    asked = {re.sub(r'(?<=..)e?s$', '', word) for word in re.findall(r'\w{3,}', words.lower())} - {'the', 'and', 'for', 'from', 'with'}
    return sum(bool(re.search(rf'\b{re.escape(word)}', title.lower())) for word in asked)


def paintings(words):
    hits = data(f'https://www.wikiart.org/en/search/{urllib.parse.quote(words)}/1?json=2')
    return [Found(f"{hit['title']} / {hit['artistName']} {hit.get('yearAsString') or ''}".strip(), *[hit['image'].split('!')[0]] * 2, f"https://www.wikiart.org/en/search/{urllib.parse.quote(words)}/1") for hit in hits or []]


# --- the thing itself ---

def nature(words):
    name, _, state = words.rpartition(' ')
    kind, value = STATES.get(state.lower(), ('', '')) if name else ('', '')
    asked = f'taxon_name={urllib.parse.quote(name)}&term_id={kind}&term_value_id={value}' if kind else f'taxon_name={urllib.parse.quote(words)}'
    hits = data(f'https://api.inaturalist.org/v1/observations?{asked}&photos=true&quality_grade=research&order_by=votes&per_page=30&locale=en')['results']
    return [Found(f"{(hit.get('taxon') or {}).get('preferred_common_name') or hit['species_guess']}, {(hit.get('observed_on') or '')[:7]}", *(hit['photos'][0]['url'].replace('/square.', f'/{size}.') for size in ('medium', 'original')), hit['uri']) for hit in hits if hit.get('photos')]


def land(words):
    answer = json.loads(fetch(f'https://www.geograph.org.uk/syndicator.php?format=JSON&text={urllib.parse.quote_plus(words)}&perpage=30').decode('latin-1'))
    return [Found(re.sub(r'^\w+ : ', '', plain(hit['title'])), *[hit['thumb'].replace('_120x120', '')] * 2, hit['link']) for hit in answer.get('items', []) if hit.get('thumb')]


def victoria(words):
    hits = data(f'https://api.vam.ac.uk/v2/objects/search?q={urllib.parse.quote_plus(words)}&images_exist=1&page_size=12')['records']
    return [Found(f"{hit['_primaryTitle'] or hit['objectType']}, {hit['_primaryDate']}", *(hit['_images']['_iiif_image_base_url'] + f'full/!{size},{size}/0/default.jpg' for size in (600, 1600)), f"https://collections.vam.ac.uk/item/{hit['systemNumber']}/") for hit in hits if hit.get('_images', {}).get('_iiif_image_base_url')]


def cleveland(words):
    hits = data(f'https://openaccess-api.clevelandart.org/api/artworks/?q={urllib.parse.quote_plus(words)}&has_image=1&limit=12')['data']
    return [Found(f"{hit['title']}, {hit.get('creation_date') or ''}", hit['images']['web']['url'], (hit['images'].get('print') or hit['images']['web'])['url'], hit['url']) for hit in hits if (hit.get('images') or {}).get('web')]


def metropolitan(words):
    museum = 'https://collectionapi.metmuseum.org/public/collection'
    numbers = data(f'{museum}/v1.1/search?q={urllib.parse.quote(words)}&hasImages=true&offset=0&limit=16').get('objectIDs') or []
    with ThreadPoolExecutor(4) as pool:
        hits = list(pool.map(lambda number: data(f'{museum}/v1/objects/{number}'), numbers[:16]))
    return [Found(f"{hit['title']}, {hit['objectDate']}", hit['primaryImageSmall'], hit['primaryImage'] or hit['primaryImageSmall'], hit['objectURL']) for hit in hits if hit.get('primaryImageSmall')]


def things(words):
    return together(words, victoria, cleveland, metropolitan)


def polyhaven(words):
    wanted = words.lower().split()
    def matches(name, one):
        return all(any(word in place for place in (name, *one.get('tags', []), *one.get('categories', []))) for word in wanted)
    return [Found(one['name'], f'https://cdn.polyhaven.com/asset_img/thumbs/{name}.png?width=512&height=512', f'https://dl.polyhaven.org/file/ph-assets/Textures/jpg/2k/{name}/{name}_diff_2k.jpg', f'https://polyhaven.com/a/{name}')
            for name, one in data('https://api.polyhaven.com/assets?t=textures').items() if matches(name, one)]


def ambient(words):
    hits = data(f'https://ambientcg.com/api/v2/full_json?q={urllib.parse.quote_plus(words)}&type=Material&limit=20&include=previewData')['foundAssets']
    found = []
    for hit in hits:
        sizes = {int(size.split('-')[0]): address for size, address in (hit.get('previewImage') or {}).items() if 'JPG' in size or 'PNG' in size}
        flat = re.search(r'color_url=([^&"\\]+)', json.dumps(hit.get('previewLinks') or ''))
        if sizes:
            found.append(Found(hit['displayName'], sizes.get(512) or sizes[max(sizes)], flat[1] if flat else sizes[max(sizes)], hit['shortLink']))
    return found


def ground(words):
    """On the sheet a ball shows how deep it is. In full size comes the flat picture of the ground itself."""
    return together(words, polyhaven, ambient)


def shapes(words):
    hits = data(f'https://api.sketchfab.com/v3/search?type=models&q={urllib.parse.quote(words)}&count=24&sort_by=-likeCount')['results']
    found = []
    for hit in hits:
        sizes = sorted(hit['thumbnails']['images'], key=lambda one: one['width'])
        if sizes and int(hit['publishedAt'][:4]) <= BY_HAND and not hit.get('isAgeRestricted'):
            found.append(Found(f"{hit['publishedAt'][:4]} {hit['name']}", next((one for one in sizes if one['width'] >= 400), sizes[-1])['url'], sizes[-1]['url'], hit['viewerUrl']))
    return found


def photos(words):
    hits = data(f"https://www.flickr.com/services/feeds/photos_public.gne?tags={urllib.parse.quote(','.join(words.split()))}&tagmode=all&format=json&nojsoncallback=1")['items']
    return [Found(plain(hit['title']), *(hit['media']['m'].replace('_m.', f'_{size}.') for size in 'zb'), hit['link']) for hit in hits]


def wiki(words):
    """The collections whose name begins with these words. Only if there is none, what the search finds, because it is often too busy."""
    asks = 'https://commons.wikimedia.org/w/api.php?format=json&action='
    def files(way):
        pages = data(f'{asks}query&{way}&prop=imageinfo&iiprop=url%7Cmime&iiurlwidth=640').get('query', {}).get('pages', {}).values()
        hits = [(page['title'][5:], page['imageinfo'][0]) for page in pages if page.get('imageinfo')]
        return [Found(title, one['thumburl'], one['url'], one['descriptionurl']) for title, one in hits if one['mime'].startswith('image/') and one.get('thumburl')]
    names = [name.partition(':')[2] for name in data(f'{asks}opensearch&namespace=14&limit=20&search={urllib.parse.quote("Category:" + words)}')[1]]
    names = sorted((name for name in names if re.match(rf'{re.escape(words)}(?:e?s)?(?! ?-)\b', name, flags=re.I)), key=len)
    if names:
        print('Collections:', ', '.join(names))
    groups = [files(f'generator=categorymembers&gcmtype=file&gcmlimit=30&gcmtitle={urllib.parse.quote("Category:" + name)}') for name in names[:4]]
    return in_turns(groups) if any(groups) else files(f'generator=search&gsrnamespace=6&gsrlimit=30&gsrsearch={urllib.parse.quote(words)}')


def together(words, *sources):
    """Several sources on one sheet. If one of them does not answer, the others still do."""
    groups, refused = [], []
    for source in sources:
        try:
            groups.append(source(words))
        except Refused as error:
            refused.append(str(error))
    if refused:
        print('Without', ', '.join(refused))
    if refused and not any(groups):
        raise Refused(', '.join(refused))
    return in_turns(groups)


# --- a page that one has found by words ---

def page(address):
    """Every picture of a page, of a feed, or of an open board on Pinterest."""
    if re.match(r'https?://(?:\w+\.)?pinterest\.[\w.]+/[\w-]+/[\w-]+/?$', address):
        address = address.rstrip('/') + '.rss'
    source = text(address)
    whole = html.unescape(source) if source.lstrip().startswith('<?xml') else source
    return [Found(Path(urllib.parse.unquote(urllib.parse.urlsplit(one).path)).stem, one, whole_size(one), address) for one in pictures_in(whole, address)]


def whole_size(address):
    """Pinterest and WordPress write the size of a small copy into its address."""
    return re.sub(r'-\d+x\d+(?=\.\w+$)', '', re.sub(r'(?<=pinimg\.com)/(?:236|474)x/', '/736x/', address))


def pictures_in(source, address):
    """The addresses of all pictures, the largest one that the page offers, without small signs."""
    found = []
    for tag in re.findall(r'<(?:img|source)\b[^>]*>|<a\b[^>]*href="[^"]+"|<meta\b[^>]*og:image[^>]*>', source, flags=re.I):
        given = dict(re.findall(r'([\w-]+)\s*=\s*"([^"]*)"', tag))
        several = given.get('srcset') or given.get('data-srcset') or ''
        sizes = [(float(size or 1), one) for one, size in re.findall(r'([^\s,]+)(?:\s+([\d.]+)[wx])?(?:,|$)', several)]
        one = max(sizes)[1] if sizes else given.get('data-src') or given.get('src') or given.get('content') or given.get('href') or ''
        if tag.startswith('<a') and not re.search(rf'{PICTURE}(?:\?|$)', one, flags=re.I):
            continue
        small = any(given.get(side, '').isdigit() and int(given[side]) < 120 for side in ('width', 'height'))
        if one and not small and not one.startswith('data:') and not re.search(r'\.svg|favicon|sprite|avatar|emoji|/icons?[/-]|logo', one, flags=re.I):
            found.append(urllib.parse.urljoin(address, html.unescape(one)))
    if len(set(found)) < 4:  # the page writes its pictures with a script, so they only stand in its data
        found += [one.replace('\\/', '/') for one in re.findall(rf'https?:(?:\\?/){{2}}[^"\'\s<>()]+?{PICTURE}(?=["\'\s\\?)])', source, flags=re.I)]
    return list(dict.fromkeys(found))


SOURCES = {  # name: (what it finds, how one asks it)
    'games': ('the official pictures of one game, by its name', games),
    'trailer': ('stills of a game in movement, by its name', None),
    'menus': ('menus, maps and the signs on the screen of one game, by its name', menus),
    'films': ('stills of one film, by its name', films),
    'animation': ('storyboards, colour scripts, backgrounds and figure sheets of animated films', animation),
    'drawings': (f'what people drew up to {BY_HAND}, so before generated pictures', drawings),
    'paintings': ('painted land, light, weather and people at work', paintings),
    'nature': ('plants and animals outside, by their name', nature),
    'land': ('land, farms, mills, weirs and ways in Britain and Ireland', land),
    'things': ('old tools, clothes, pots and furniture from three museums', things),
    'ground': ('earth, stone, bark, wood and roofs from near', ground),
    'shapes': (f'figures and things that others modelled up to {BY_HAND}', shapes),
    'photos': ('new photographs of anything, by single words', photos),
    'wiki': ('old engravings, machines, places, how something works', wiki),
    'page': ('every picture of a page, a feed or an open board on Pinterest, by its address', page),
}


# --- a film ---

def stills(words, folder, number=1, start=None, end=None):
    """Thirty stills of a trailer, or of a few seconds of it if one wants to see one movement."""
    if not shutil.which('ffmpeg'):
        sys.exit('The stills need ffmpeg.')
    game = the_game(words)
    shown = (game or {}).get('movies') or []
    for at, one in enumerate(shown, 1):
        print(f"{'->' if at == number else '  '} --film {at}: {one['name']}")
    if not 0 < number <= len(shown):
        return []
    address = shown[number - 1]['hls_h264']
    sizes = {int(height): name for height, name in re.findall(r'RESOLUTION=\d+x(\d+).*\n(\S+)', text(address))}
    address = urllib.parse.urljoin(address, sizes[max([height for height in sizes if height <= 720] or [min(sizes)])])
    length = sum(float(seconds) for seconds in re.findall(r'#EXTINF:([\d.]+)', text(address)))
    start, end = max(0, start or 0), min(length, end or length)
    if end <= start:
        sys.exit(f'This film is {length:.0f} seconds long.')
    every = max((end - start) / MOST, 1 / 30)
    done = subprocess.run(['ffmpeg', '-v', 'error', '-y', '-user_agent', NAME, '-ss', f'{start:.3f}', '-t', f'{end - start:.3f}', '-i', address, '-vf', f'fps={1 / every:.5f},scale=-2:720', '-q:v', '3', str(folder / 'still-%02d.jpg')])
    if done.returncode:
        raise Refused('The film could not be read')
    return [Found(f'{start + at * every:.1f} s', str(still), str(still), game['page']) for at, still in enumerate(sorted(folder.glob('still-*.jpg')))]


# --- the sheet ---

def opened(address):
    from PIL import Image
    try:
        picture = Image.open(BytesIO(fetch(address) if address.startswith('http') else Path(address).read_bytes()))
        return picture.convert('RGB')
    except (Refused, OSError, ValueError, Image.DecompressionBombError):
        return None


def new_ones(loaded):
    """Leaves out small signs, empty pictures, and what stands there already."""
    seen, kept = set(), []
    for one, picture in loaded:
        if picture is None or min(picture.size) < 90:
            continue
        tiny = picture.convert('L').resize((12, 12)).tobytes()
        look = tuple(light // 12 for light in tiny)
        if max(tiny) - min(tiny) > 6 and look not in seen:
            seen.add(look)
            kept.append((one, picture))
    return kept


def sheet(found, out):
    """Lays what really is a picture on one sheet, and gives back the list with the numbers that stand there."""
    from PIL import Image, ImageDraw, ImageFont
    with ThreadPoolExecutor(6) as pool:
        loaded = new_ones(zip(found, pool.map(lambda one: opened(one.small), found)))[:MOST]
    wide, gap, words = CELL[0], 10, 28
    for _, picture in loaded:
        picture.thumbnail(CELL)
    rows = [loaded[at:at + COLUMNS] for at in range(0, len(loaded), COLUMNS)]
    tall = [max(picture.height for _, picture in row) for row in rows]
    page = Image.new('RGB', (COLUMNS * (wide + gap) + gap, sum(tall) + len(rows) * (words + gap) + gap), 'white')
    draw, font, top, number = ImageDraw.Draw(page), ImageFont.truetype(str(LETTERS), 20), gap, 0
    for row, high in zip(rows, tall):
        for column, (one, picture) in enumerate(row):
            left, number = gap + column * (wide + gap), number + 1
            page.paste(picture, (left + (wide - picture.width) // 2, top + high - picture.height))
            title = f'{number}  {one.title}'
            while draw.textlength(title, font) > wide:
                title = title[:-2]
            draw.text((left, top + high + 4), title, 'black', font)
        top += high + words + gap
    page.save(out, quality=88)
    return [one for one, _ in loaded]


def take(folder, numbers):
    """Brings single pictures in full size, and prints the lines for the notes."""
    from PIL import Image
    listed = [Found(*one) for one in json.loads((folder / 'list.json').read_text(encoding='utf-8'))]
    missing = [number for number in numbers if not 0 < number <= len(listed)]
    if missing:
        sys.exit(f'The sheet goes from 1 to {len(listed)}.')
    for number in numbers:
        one = listed[number - 1]
        picture = opened(one.large) or opened(one.small)
        if picture is None:
            print(f'{number}. {one.title}: it did not come. {one.page}')
            continue
        size = picture.size
        picture.thumbnail((2400, 2400), Image.LANCZOS)
        out = folder / f'{number:02d}.jpg'
        picture.save(out, quality=92)
        print(f'{number}. {out.as_posix()}\n   {one.title}, {size[0]}x{size[1]}, {one.page}')


def folder_of(home, source, words, *rest):
    name = re.sub(r'[^\w]+', '-', f'{source} {words}'.lower()).strip('-')[:80] + ''.join(f'-{one:g}' for one in rest if one is not None)
    return home / 'references' / 'found' / name


def main(source, words, home, numbers=(), again=False, film=None, start=None, end=None):
    """Finds pictures once and keeps them for everybody on this computer. Gives 1 if there is nothing to look at."""
    words = ' '.join(words).strip()
    if source not in SOURCES or not words:
        print('Say where to look, and then the words.\n')
        for name, (finds, _) in SOURCES.items():
            print(f'  {name:<10} {finds}')
        return source is not None
    try:
        import PIL  # noqa: F401
    except ImportError:
        sys.exit('The sheet needs Pillow: python3 -m pip install pillow')
    folder = folder_of(home, source, words, film, start, end)
    listed, out = folder / 'list.json', folder / 'sheet.jpg'
    fresh = listed.is_file() and out.is_file() and time.time() - listed.stat().st_mtime < DAYS * 86400
    if again or not fresh:
        folder.mkdir(parents=True, exist_ok=True)
        try:
            found = stills(words, folder, film or 1, start, end) if source == 'trailer' else SOURCES[source][1](words)
        except Refused as error:
            print(f'{error}. Nobody works around that. Take another source, open the page yourself, or ask once more in an hour.')
            return 1
        found = sheet(found[:MOST + 10], out) if found else []
        if not found:
            print(f'Nothing in {source} for "{words}". Try fewer words, the word of somebody who works with it, or another source.')
            return 1
        listed.write_text(json.dumps(found, ensure_ascii=False, indent=1), encoding='utf-8')
    if numbers:
        take(folder, numbers)
    else:
        print(f'{len(json.loads(listed.read_text(encoding="utf-8")))} pictures: {out.as_posix()}')
        print('Open the sheet, choose, and add --take with the numbers to the same words.')
    return 0

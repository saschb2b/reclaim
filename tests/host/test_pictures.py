"""The finder of pictures, without the web: what it takes out of an answer, what it leaves out, and that it takes a no for a no."""
import contextlib
import importlib.util
import io
import json
import re
import sys
import tempfile
import unittest
import urllib.error
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
import pictures
import reclaim

HAS_PICTURES = importlib.util.find_spec('PIL')
SKILL = (ROOT / '.claude/skills/find-references/SKILL.md').read_text(encoding='utf-8')


def drawing(year, rating='nonadult', kind='image', title='A board &amp;amp; more', story=''):
    return (f'<item><title>{title}</title><link>https://there/{year}</link><pubDate>Mon, 28 Sep {year} 13:52:51 PDT</pubDate><media:rating>{rating}</media:rating>'
            f'<media:description type="html">{story}</media:description><media:content url="https://there/{year}.jpg?a=1&amp;b=2" height="3" medium="{kind}"/></item>')


class AnswerTests(unittest.TestCase):
    def test_the_skill_names_every_source(self):
        table = SKILL[SKILL.index('## Where to look'):SKILL.index('## How one chooses')]
        for name in pictures.SOURCES:
            self.assertIn(f'`{name}`', table)
        self.assertIn('fifteen sources', SKILL)
        self.assertEqual(len(pictures.SOURCES), 15)

    def test_it_says_neither_who_we_are_nor_that_it_is_a_browser(self):
        self.assertIsNone(re.search('reclaim|taper|mozilla|chrome|@', pictures.NAME, flags=re.I))

    def test_only_what_people_drew_and_nothing_for_adults(self):
        feed = drawing(2015) + drawing(2024) + drawing(2016, 'adult') + drawing(2017, kind='document') + drawing(pictures.BY_HAND)
        found = list(pictures.by_hand(feed, 'boards'))
        self.assertEqual([one.title for one in found], ['2015 A board & more', f'{pictures.BY_HAND} A board & more'])
        self.assertEqual(found[0].small, 'https://there/2015.jpg?a=1&b=2')

    def test_a_drawing_counts_when_its_title_names_what_was_asked(self):
        feed = (drawing(2015, title='A hand') + drawing(2016, title='My long story', story='She took the hat in her hand') + drawing(2017, title='The day from before')
                + drawing(2018, title='Two hands and a hat') + drawing(2019, title='Hands', story='The captive waits') + drawing(2020, title='Hands tied'))
        with mock.patch.object(pictures, 'text', side_effect=[feed, feed, '', '']):
            self.assertEqual([one.title for one in pictures.drawings('hands from the hat')], ['2018 Two hands and a hat', '2015 A hand'])
        self.assertEqual([one.title for one in pictures.by_hand(drawing(2020, title='Hands tied'), 'tied knot')], ['2020 Hands tied'])

    def test_the_pictures_of_a_page(self):
        source = '''<meta property="og:image" content="https://there/first.jpg"><img src="/a/bucket.jpg" width="600">
            <img src="small.jpg" srcset="/a/hoop-300.jpg 300w, /a/hoop-900.jpg 900w"><img class="late" src="data:image/gif;base64,AA" data-src="late.webp">
            <img src="me.png" width="32"><img src="/logo.png"><img src="sign.svg"><a href="/a/large.JPG">large</a><a href="/other.html">no</a><img src="/a/bucket.jpg">'''
        self.assertEqual(pictures.pictures_in(source, 'https://there/page/'),
                         ['https://there/first.jpg', 'https://there/a/bucket.jpg', 'https://there/a/hoop-900.jpg', 'https://there/page/late.webp', 'https://there/a/large.JPG'])

    def test_a_page_that_keeps_its_pictures_in_a_script(self):
        source = r'<script>{"one":"https:\/\/there\/a.jpg","two":"https:\/\/there\/b.png?w=9","three":"https:\/\/there\/words.html"}</script>'
        self.assertEqual(pictures.pictures_in(source, 'https://there/'), ['https://there/a.jpg', 'https://there/b.png'])

    def test_an_open_board_is_read_from_its_feed(self):
        feed = '<?xml version="1.0"?><rss><channel><title>Board</title><item>&lt;img src="https://i.pinimg.com/236x/1/2/hat.jpg"&gt;</item></channel></rss>'
        with mock.patch.object(pictures, 'text', return_value=feed) as asked:
            found = pictures.page('https://www.pinterest.com/somebody/hats-and-more/')
        asked.assert_called_once_with('https://www.pinterest.com/somebody/hats-and-more.rss')
        self.assertEqual(found, [pictures.Found('hat', 'https://i.pinimg.com/236x/1/2/hat.jpg', 'https://i.pinimg.com/736x/1/2/hat.jpg', 'https://www.pinterest.com/somebody/hats-and-more.rss')])

    def test_young_ones_tracks_and_autumn(self):
        for words, asked in (('canis lupus track', 'taxon_name=canis%20lupus&term_id=22&term_value_id=26&'), ('canis lupus', 'taxon_name=canis%20lupus&'), ('track', 'taxon_name=track&')):
            with mock.patch.object(pictures, 'data', return_value={'results': []}) as service:
                self.assertEqual(pictures.nature(words), [])
            self.assertIn('?' + asked + 'photos=true', service.call_args.args[0])
        for state in pictures.STATES:
            self.assertTrue(f'`{state}`' in SKILL or state in ('larva', 'bud'), state)

    def test_the_whole_picture_behind_a_small_copy(self):
        self.assertEqual(pictures.whole_size('https://there/up/a-map-500x281.jpg'), 'https://there/up/a-map.jpg')
        self.assertEqual(pictures.whole_size('https://there/236x/a-map.jpg'), 'https://there/236x/a-map.jpg')

    def test_one_sheet_shows_many(self):
        self.assertEqual(pictures.in_turns([['a', 'b', 'c'], [], ['d']]), ['a', 'd', 'b', 'c'])
        self.assertEqual(pictures.evenly(list(range(100)), 4), [0, 33, 66, 99])

    def test_one_museum_is_shut_and_the_others_are_open(self):
        def shut(words):
            raise pictures.Refused('one answers 403')
        with contextlib.redirect_stdout(io.StringIO()) as said:
            self.assertEqual(pictures.together('a pot', shut, lambda words: [words]), ['a pot'])
            with self.assertRaises(pictures.Refused):
                pictures.together('a pot', shut, lambda words: [])
        self.assertIn('Without one answers 403', said.getvalue())


@unittest.skipUnless(HAS_PICTURES, 'needs Pillow')
class SheetTests(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.home = Path(folder.name)

    def file(self, name, size=(300, 200), ground='white', patch=None):
        from PIL import Image
        picture = Image.new('RGB', size, ground)
        if patch:
            picture.paste('black', patch)
        picture.save(self.home / name)
        return pictures.Found(name, str(self.home / name), str(self.home / name), f'https://there/{name}')

    def ask(self, *words):
        given = reclaim.arguments().parse_args(['find', *words])
        with contextlib.redirect_stdout(io.StringIO()) as said:
            done = pictures.main(given.source, given.words, self.home, given.take, given.again, given.film, given.start, given.end)
        return done, said.getvalue()

    def test_what_is_empty_small_or_there_already_stays_out(self):
        left, right = (0, 0, 150, 200), (150, 0, 300, 200)
        found = [self.file('left.png', patch=left), self.file('empty.png', ground='black'), self.file('again.png', (600, 400), patch=(0, 0, 300, 400)),
                 self.file('sign.png', (60, 40), patch=(0, 0, 30, 40)), self.file('right.png', patch=right)]
        self.assertEqual([one.title for one in pictures.sheet(found, self.home / 'sheet.jpg')], ['left.png', 'right.png'])

    def test_nobody_is_asked_twice(self):
        source = mock.Mock(return_value=[self.file('left.png', patch=(0, 0, 150, 200)), self.file('right.png', patch=(150, 0, 300, 200))])
        with mock.patch.dict(pictures.SOURCES, land=('', source)):
            self.assertEqual(self.ask('land', 'peat', 'bog')[0], 0)
            done, said = self.ask('land', 'peat', 'bog', '--take', '2')
            source.assert_called_once_with('peat bog')
            self.assertEqual(done, 0)
            self.assertIn('right.png, 300x200, https://there/right.png', said)
            self.assertTrue((self.home / 'references/found/land-peat-bog/02.jpg').is_file())
            with self.assertRaises(SystemExit):
                self.ask('land', 'peat', 'bog', '--take', '3')
            self.ask('land', 'peat', 'bog', '--again')
            self.assertEqual(source.call_count, 2)

    def test_a_no_is_a_no(self):
        answer = urllib.error.HTTPError('https://api.inaturalist.org/v1', 403, 'no', {}, None)
        with mock.patch('urllib.request.urlopen', side_effect=answer) as asked:
            done, said = self.ask('nature', 'golden', 'plover')
        self.assertEqual((done, asked.call_count), (1, 1))
        self.assertIn('api.inaturalist.org answers 403', said)

    def test_what_the_search_says_about_itself_is_passed_on(self):
        busy = json.dumps({'error': {'code': 'busy', 'info': 'Search is too busy.'}}).encode()
        with mock.patch.object(pictures, 'fetch', return_value=busy):
            done, said = self.ask('wiki', 'bucket')
        self.assertEqual(done, 1)
        self.assertIn('Search is too busy.', said)

    def test_without_words_it_names_the_sources(self):
        for words, good in (((), 0), (('land',), 1), (('nowhere', 'a', 'pot'), 1)):
            done, said = self.ask(*words)
            self.assertEqual(done, good)
            for name in pictures.SOURCES:
                self.assertIn(name, said)


if __name__ == '__main__':
    unittest.main()

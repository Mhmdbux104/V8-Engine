

from main import *
import unittest
import unittest.mock


class ResultIterator():
  def __init__(self, items):
    self.items = items
    self.results = []

  def __iter__(self):
    self.it = iter(self.items)
    self.results = []
    return self

  def __next__(self):
    self.results.append(next(self.it))


class Tests(unittest.TestCase):

  def _test_random_iter(self, first_left, first_right):
    it1 = ResultIterator([1, 2, 3])
    it2 = ResultIterator([4, 5, 6])

    res = random_iter(iter(it1), iter(it2))
    next(res)
    self.assertEqual(it1.results, [1])
    self.assertEqual(it2.results, [4])
    next(res)
    next(res)
    self.assertEqual(it1.results, first_left)
    self.assertEqual(it2.results, first_right)
    next(res)
    next(res)
    self.assertEqual(it1.results, [1, 2, 3])
    self.assertEqual(it2.results, [4, 5, 6])
    with self.assertRaises(StopIteration):
      next(res)
    self.assertEqual(it1.results, [1, 2, 3])
    self.assertEqual(it2.results, [4, 5, 6])

  @unittest.mock.patch('random.choice', side_effect=lambda x: x[0])
  def test_random_iter_left(self, choice_patched):
    self._test_random_iter([1, 2, 3], [4])

  @unittest.mock.patch('random.choice', side_effect=lambda x: x[-1])
  def test_random_iter_right(self, choice_patched):
    self._test_random_iter([1], [4, 5, 6])

  def _test_random_iter_empty(self, left, right):
    it1 = ResultIterator(left)
    it2 = ResultIterator(right)

    res = random_iter(iter(it1), iter(it2))
    with self.assertRaises(StopIteration):
      next(res)

  @unittest.mock.patch('random.choice', side_effect=lambda x: x[0])
  def test_random_iter_left_empty(self, choice_patched):
    self._test_random_iter_empty([], [4, 5, 6])

  @unittest.mock.patch('random.choice', side_effect=lambda x: x[0])
  def test_random_iter_right_empty(self, choice_patched):
    self._test_random_iter_empty([1, 2, 3], [])

  @unittest.mock.patch('random.choice', side_effect=lambda x: x[0])
  def test_random_iter_left_empty(self, choice_patched):
    it1 = ResultIterator([1, 2, 3])
    it2 = ResultIterator([])

    res = random_iter(iter(it1), iter(it2))
    with self.assertRaises(StopIteration):
      next(res)

  @unittest.mock.patch('main.skip', return_value=False)
  @unittest.mock.patch('main.random_choice', side_effect=lambda x: x[0])
  @unittest.mock.patch('main.random_shuffle', side_effect=lambda x: x)
  def test_basic(self, skip_patched, choice_patched, shuffle_patched):
    exp = RecWrapper()
    def infix(op):
      return Binary(f'%s {op} %s', exp, exp)

    choices = [Identifier('a'), Identifier('b'), infix('*')]
    exp.finalize(OneOf(*choices))

    root = exp.init(0)

    count = 0
    for i, _ in enumerate(exp.advance(root)):
      count += 1
      print(exp.get_value(root))
    print(count)


  @unittest.mock.patch('main.skip', return_value=False)
  @unittest.mock.patch('main.random_choice', side_effect=lambda x: x[0])
  @unittest.mock.patch('main.random_shuffle', side_effect=lambda x: x)
  def test_binary(self, skip_patched, choice_patched, shuffle_patched):
    exp = Binary(f'%s + %s', Identifier('a'), Identifier('b'))
    root = exp.init(0)

    count = 0
    for _ in exp.advance(root):
      count += 1
      self.assertEqual(exp.get_value(root), 'a + b')
    self.assertEqual(count, 1)


if __name__ == '__main__':
  unittest.main()

// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-lineBreakStyle license that can be
// found in the LICENSE file.

// Flags: --harmony-intl-segmenter

const string = `
Your balance is $1,234.56... I think.
Parlez-vous fran\u00E7ais ?
No... Really???
A\u0301
Twas brillig, and the slithy toves
  Did gyre and gimble in the wabe:
All mimsy were the borogoves,
  And the mome raths outgrabe.
"Beware the Jabberwock, my son!
  The jaws that bite, the claws that catch!
Beware the Jubjub bird, and shun
  The frumious Bandersnatch!"
He took his vorpal sword in hand:
  Long time the manxome foe he sought --
So rested he by the Tumtum tree,
  And stood awhile in thought.
And, as in uffish thought he stood,
  The Jabberwock, with eyes of flame,
Came whiffling through the tulgey wood,
  And burbled as it came!
One, two! One, two! And through and through
  The vorpal blade went snicker-snack!
He left it dead, and with its head
  He went galumphing back.
"And, has thou slain the Jabberwock?
  Come to my arms, my beamish boy!
O frabjous day! Callooh! Callay!'
  He chortled in his joy.
Twas brillig, and the slithy toves
  Did gyre and gimble in the wabe:
All mimsy were the borogoves,
  And the mome raths outgrabe.
`;

var expected = [
["\n", "sep"],
["Your balance is $1,234.56... ", "term"],
["I think.\n", "term"],
["Parlez-vous français ?\n", "term"],
["No... ", "term"],
["Really???\n", "term"],
["Á\n", "sep"],
["Twas brillig, and the slithy toves\n", "sep"],
["  Did gyre and gimble in the wabe:\n", "sep"],
["All mimsy were the borogoves,\n", "sep"],
["  And the mome raths outgrabe.\n", "term"],
["\"Beware the Jabberwock, my son!\n", "term"],
["  The jaws that bite, the claws that catch!\n", "term"],
["Beware the Jubjub bird, and shun\n", "sep"],
["  The frumious Bandersnatch!\"\n", "term"],
["He took his vorpal sword in hand:\n", "sep"],
["  Long time the manxome foe he sought --\n", "sep"],
["So rested he by the Tumtum tree,\n", "sep"],
["  And stood awhile in thought.\n", "term"],
["And, as in uffish thought he stood,\n", "sep"],
["  The Jabberwock, with eyes of flame,\n", "sep"],
["Came whiffling through the tulgey wood,\n", "sep"],
["  And burbled as it came!\n", "term"],
["One, two! ", "term"],
["One, two! ", "term"],
["And through and through\n", "sep"],
["  The vorpal blade went snicker-snack!\n", "term"],
["He left it dead, and with its head\n", "sep"],
["  He went galumphing back.\n", "term"],
["\"And, has thou slain the Jabberwock?\n", "term"],
["  Come to my arms, my beamish boy!\n", "term"],
["O frabjous day! ", "term"],
["Callooh! ", "term"],
["Callay!'\n", "term"],
["  He chortled in his joy.\n", "term"],
["Twas brillig, and the slithy toves\n", "sep"],
["  Did gyre and gimble in the wabe:\n", "sep"],
["All mimsy were the borogoves,\n", "sep"],
["  And the mome raths outgrabe.\n", "term"]
];

const segmenter = new Intl.Segmenter('en', {granularity: 'sentence'});
const iterator = segmenter.segment(string);
var i = 0;
for (let {segment, breakType} of iterator) {
  assertEquals(expected[i][0], segment);
  assertEquals(expected[i][1], breakType);
  i++;
}

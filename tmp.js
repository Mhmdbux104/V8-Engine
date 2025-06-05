const sample_one_byte =
`When Mr. Bilbo Baggins of Bag End announced that he would shortly be
celebrating his eleventy-first birthday with a party of special
magnificence, there was much talk and excitement in Hobbiton.
Bilbo was very rich and very peculiar, and had been the
wonder of the Shire for sixty years, ever since his remarkable`;

const s00 = %FlattenString(sample_one_byte.substring(0, 8));
const s01 = %FlattenString(sample_one_byte.substring(8, 16));

console.log(s00);
console.log(s01);
console.log(s00 + s01 + s00 + s01);

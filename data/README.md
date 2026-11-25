# Included CoverType inputs

Source: Blackard, J. (1998), Covertype, UCI Machine Learning Repository.
https://doi.org/10.24432/C50K5N
Licence: Creative Commons Attribution 4.0 (CC BY 4.0).
https://creativecommons.org/licenses/by/4.0/

The three CSV files are ready to run; downloading or generating data is unnecessary.
They contain 10,000, 100,000 and 581,012 rows respectively, each with 11 features.

Changes from the original dataset: select the first 10 numeric terrain fields;
replace the aspect angle with sine and cosine; apply population z-score scaling
using the complete dataset; shuffle rows with seed 42; take nested prefixes;
round to eight decimal places. Exclude the original label and 44 binary fields.

The input files are headerless. Full feature names, transformation statistics,
source URL and SHA-256 hashes are recorded in covertype_metadata.json.
These are unsupervised clustering inputs; no forest-type accuracy is claimed.

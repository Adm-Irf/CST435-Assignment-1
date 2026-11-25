# Sources, dataset licence and attribution

Accessed 25 November 2026. Algorithm code was written for this assignment;
no external K-means implementation was copied.

## Real dataset

Blackard, J. (1998). **Covertype [Dataset]**. UCI Machine Learning Repository.
DOI: [10.24432/C50K5N](https://doi.org/10.24432/C50K5N).

- Source page: https://archive.ics.uci.edu/dataset/31/covertype
- Original download: https://archive.ics.uci.edu/ml/machine-learning-databases/covtype/covtype.data.gz
- Licence: [Creative Commons Attribution 4.0](https://creativecommons.org/licenses/by/4.0/)
- Original archive SHA-256: `614360d0257557dd1792834a85a1cdebfadc3c4f30b011d56afee7ffb5b15771`
- Checksum independently published in the official scikit-learn GitHub loader:
  https://github.com/scikit-learn/scikit-learn/blob/main/sklearn/datasets/_covtype.py

**Changes made:** selected the first ten numeric terrain fields; replaced aspect
with sine/cosine; applied population z-score standardization; shuffled rows with
seed 42; selected nested input sizes; rounded to eight decimal places.
Excluded the 44 binary columns and final forest-type label. This produces eleven
features. See `scripts/prepare_data.py` and `data/covertype_metadata.json`.
The original compressed data is redistributed in the ZIP with this attribution.

## Algorithm and libraries

- K-means guide: https://scikit-learn.org/stable/modules/clustering.html#k-means
- Official K-means code for further reading (not copied or required):
  https://github.com/scikit-learn/scikit-learn/blob/main/sklearn/cluster/_kmeans.py
- OpenMP specifications: https://www.openmp.org/specifications/
- LLVM OpenMP source: https://github.com/llvm/llvm-project/tree/main/openmp
  (further reading; not the runtime used in this build).
- GCC libgomp runtime used here: https://gcc.gnu.org/onlinedocs/libgomp/
- Open MPI: https://www.open-mpi.org/ and https://github.com/open-mpi/ompi
- CUDA guide: https://docs.nvidia.com/cuda/cuda-programming-guide/index.html
- CUDA samples: https://github.com/NVIDIA/cuda-samples
- Spark cluster overview: https://spark.apache.org/docs/latest/cluster-overview.html
- Spark repository: https://github.com/apache/spark
- Official Python container source: https://github.com/docker-library/python

## Efficiency and limitations

- Cornell Center for Advanced Computing, Amdahl's Law:
  https://cvw.cac.cornell.edu/parallel/efficiency/amdahls-law
- Yan, B. and Regueiro, R. A. (2018), Superlinear speedup phenomenon in parallel
  3D DEM simulations of complex-shaped particles. Parallel Computing, 75, 61-87.
  https://doi.org/10.1016/j.parco.2018.03.007

These sources support the distinction between the ideal linear-scaling model
and empirical speedup affected by memory/cache behaviour. Our one-thread
diagnostics do not establish superlinear parallel scaling.

## Report format

The cover logo, group names, instructor details and academic layout come from
the user's supplied `CST435 ASSIGNMENT 1.pdf`. Its MNIST/neural-network content
was not adopted; this project remains K-means with real CoverType observations.

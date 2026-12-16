var BENCHMARK_DATA = `---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
Benchmark                                                                                                                       Time             CPU   Iterations UserCounters...
---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
Benchmarks::Memory::Workload<detail::MemoryResource<uint64_t>>/1000                                                         0.036 us        0.036 us     18666667 items_per_second=27.7829M/s
Benchmarks::Memory::Workload<detail::MemoryResource<uint64_t>>/10000                                                        0.036 us        0.036 us     19478261 items_per_second=27.7024M/s
Benchmarks::Memory::Workload<detail::MemoryResource<uint64_t>>/100000                                                       0.035 us        0.035 us     19478261 items_per_second=28.332M/s
Benchmarks::Memory::Workload<Benchmarks::Memory::StdAllocatorWrapper>/1000                                                  0.082 us        0.082 us      8960000 items_per_second=12.2009M/s
Benchmarks::Memory::Workload<Benchmarks::Memory::StdAllocatorWrapper>/10000                                                 0.081 us        0.080 us      8960000 items_per_second=12.4661M/s
Benchmarks::Memory::Workload<Benchmarks::Memory::StdAllocatorWrapper>/100000                                                0.078 us        0.078 us      8960000 items_per_second=12.7431M/s
Benchmarks::Memory::TreeLikePattern<detail::MemoryResource<uint64_t>>/1000                                                   5.34 us         5.30 us       112000 items_per_second=31.3128M/s
Benchmarks::Memory::TreeLikePattern<detail::MemoryResource<uint64_t>>/10000                                                  32.3 us         32.2 us        21333 items_per_second=51.6957M/s
Benchmarks::Memory::TreeLikePattern<detail::MemoryResource<uint64_t>>/100000                                                  382 us          384 us         1792 items_per_second=43.4407M/s
Benchmarks::Memory::TreeLikePattern<Benchmarks::Memory::StdAllocatorWrapper>/1000                                            8.41 us         8.37 us        74667 items_per_second=19.8316M/s
Benchmarks::Memory::TreeLikePattern<Benchmarks::Memory::StdAllocatorWrapper>/10000                                           67.3 us         66.3 us         8960 items_per_second=25.1408M/s
Benchmarks::Memory::TreeLikePattern<Benchmarks::Memory::StdAllocatorWrapper>/100000                                           675 us          670 us         1120 items_per_second=24.8879M/s
Benchmarks::Hashing::Morton_UnorderedMap_Lookup<std::hash<uint32_t>>/1000                                                    2592 ns         2490 ns       263529 items_per_second=401.568M/s
Benchmarks::Hashing::Morton_UnorderedMap_Lookup<std::hash<uint32_t>>/10000                                                  49184 ns        50000 ns        10000 items_per_second=200M/s
Benchmarks::Hashing::Morton_UnorderedMap_Lookup<std::hash<uint32_t>>/100000                                               1098856 ns      1098633 ns          640 items_per_second=91.0222M/s
Benchmarks::Hashing::Morton_UnorderedMap_Lookup<detail::SentinelMortonHash<uint32_t>>/1000                                   2073 ns         2093 ns       373333 items_per_second=477.866M/s
Benchmarks::Hashing::Morton_UnorderedMap_Lookup<detail::SentinelMortonHash<uint32_t>>/10000                                 40762 ns        40806 ns        17231 items_per_second=245.063M/s
Benchmarks::Hashing::Morton_UnorderedMap_Lookup<detail::SentinelMortonHash<uint32_t>>/100000                               982375 ns       976562 ns          640 items_per_second=102.4M/s
Benchmarks::Base::GetNodeID/1000                                                                                             9413 ns         9417 ns        74667 items_per_second=106.193M/s
Benchmarks::Base::GetDepthID/1000                                                                                             759 ns          767 ns      1120000 items_per_second=1.30327G/s
Benchmarks::Base::GridSpaceIndexing_GetPointGridID/1000                                                                     10412 ns        10463 ns        74667 items_per_second=95.5738M/s
Benchmarks::Base::GridSpaceIndexing_GetBoxGridID/1000                                                                       11942 ns        11963 ns        64000 items_per_second=83.5918M/s
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::Create<3, SeqExec>/10                                                      0.556 us        0.547 us      1000000
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::Create<3, SeqExec>/20                                                       1.53 us         1.53 us       448000
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::Create<3, SeqExec>/50                                                       3.97 us         3.90 us       172308
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::Create<3, SeqExec>/100                                                      8.20 us         8.20 us        89600
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::Create<3, SeqExec>/1000                                                      102 us          103 us         6400
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::Create<3, SeqExec>/10000                                                    1840 us         1843 us          373
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::Create<3, SeqExec>/100000                                                  26136 us        26442 us           26
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::Create<3, SeqExec>/1000000                                                395869 us       398438 us            2
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::Create<3, ParExec>/10                                                       1.40 us         1.35 us       497778
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::Create<3, ParExec>/20                                                       3.40 us         3.45 us       203636
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::Create<3, ParExec>/50                                                       9.51 us         8.54 us        64000
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::Create<3, ParExec>/100                                                      21.2 us         14.2 us        37333
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::Create<3, ParExec>/1000                                                      159 us          122 us         4978
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::Create<3, ParExec>/10000                                                     984 us          879 us          747
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::Create<3, ParExec>/100000                                                  14419 us        12292 us           75
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::Create<3, ParExec>/1000000                                                185006 us       182292 us            3
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/10                                 0.554 us        0.544 us      1120000
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/20                                  1.51 us         1.51 us       497778
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/50                                  3.89 us         3.92 us       179200
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/100                                 8.18 us         8.16 us        74667
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/1000                                 103 us          103 us         6400
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/10000                               1837 us         1801 us          373
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/100000                             26460 us        26442 us           26
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/1000000                           398474 us       398438 us            2
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/10                                  1.43 us         1.41 us       497778
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/20                                  3.40 us         3.35 us       224000
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/50                                  9.58 us         9.21 us        74667
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/100                                 22.2 us         17.6 us        40727
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/1000                                 157 us          143 us         4480
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/10000                                986 us          907 us          896
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/100000                             15015 us        12277 us           56
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/1000000                           188857 us       175000 us            5
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::PickSearch/100                                                               157 ns          153 ns      4480000
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::PickSearch/1000                                                              187 ns          188 ns      3733333
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::PickSearch/10000                                                             238 ns          241 ns      2986667
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::PickSearch/100000                                                            360 ns          361 ns      1947826
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::RangeSearch/100                                                              123 ns          123 ns      5600000
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::RangeSearch/1000                                                             146 ns          143 ns      4480000
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::RangeSearch/10000                                                            206 ns          209 ns      3446154
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::RangeSearch/100000                                                           409 ns          408 ns      1723077
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::FrustumCulling/1000                                                        0.170 us        0.169 us      4072727
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::FrustumCulling/10000                                                       0.264 us        0.267 us      2635294
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::CollisionDetection<SeqExec>/100                                             4.00 us         3.99 us       172308
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::CollisionDetection<SeqExec>/1000                                            81.3 us         79.5 us         7467
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::CollisionDetection<SeqExec>/10000                                           3446 us         3446 us          195
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::CollisionDetection<SeqExec>/100000                                         98805 us        98214 us            7
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::CollisionDetection<ParExec>/100                                             4.38 us         4.39 us       160000
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::CollisionDetection<ParExec>/1000                                            81.5 us         82.0 us         8960
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::CollisionDetection<ParExec>/10000                                           1023 us          858 us          747
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::CollisionDetection<ParExec>/100000                                         45116 us        13125 us           50
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::CollisionDetection__WithOtherTree/100                                       3.42 us         3.38 us       203636
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::CollisionDetection__WithOtherTree/1000                                      22.4 us         22.7 us        34462
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::CollisionDetection__WithOtherTree/10000                                      814 us          795 us          747
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::CollisionDetection__WithOtherTree/100000                                   19800 us        19761 us           34
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::RayIntersectedFirst/100                                                    0.406 us        0.405 us      1659259
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::RayIntersectedFirst/1000                                                   0.469 us        0.465 us      1445161
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::RayIntersectedFirst/10000                                                  0.839 us        0.837 us       896000
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::RayIntersectedFirst/100000                                                  1.72 us         1.69 us       407273
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::RayIntersectedAll/100                                                      0.358 us        0.353 us      2036364
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::RayIntersectedAll/1000                                                     0.400 us        0.399 us      1723077
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::RayIntersectedAll/10000                                                    0.769 us        0.767 us       896000
Benchmarks::StaticBVHBox__MBR_WithoutReverseMap::RayIntersectedAll/100000                                                    3.11 us         3.14 us       224000
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create<3, SeqExec>/10                                0.760 us        0.767 us      1120000
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create<3, SeqExec>/20                                 1.49 us         1.51 us       497778
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create<3, SeqExec>/50                                 1.88 us         1.88 us       373333
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create<3, SeqExec>/100                                3.25 us         3.22 us       213333
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create<3, SeqExec>/1000                               32.2 us         32.1 us        22400
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create<3, SeqExec>/10000                               621 us          614 us         1120
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create<3, SeqExec>/100000                            10164 us         9766 us           64
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create<3, SeqExec>/1000000                          123569 us       122396 us            6
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create<3, ParExec>/10                                 1.45 us         1.40 us       448000
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create<3, ParExec>/20                                 2.86 us         2.79 us       263529
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create<3, ParExec>/50                                 9.77 us         7.74 us        74667
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create<3, ParExec>/100                                15.5 us         14.3 us        44800
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create<3, ParExec>/1000                               63.0 us         55.8 us        11200
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create<3, ParExec>/10000                               490 us          460 us         1493
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create<3, ParExec>/100000                             7322 us         7292 us           90
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create<3, ParExec>/1000000                           84577 us        83333 us            9
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/10           0.754 us        0.750 us       896000
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/20            1.50 us         1.50 us       448000
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/50            1.90 us         1.93 us       373333
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/100           3.75 us         3.77 us       186667
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/1000          42.2 us         41.4 us        16593
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/10000          676 us          670 us         1120
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/100000       10831 us        10742 us           64
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/1000000     126780 us       122396 us            6
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/10            1.52 us         1.51 us       497778
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/20            2.95 us         2.78 us       235789
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/50            11.2 us         9.77 us       112000
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/100           17.4 us         14.8 us        49778
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/1000          67.7 us         62.8 us        11200
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/10000          500 us          500 us         1000
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/100000        7432 us         7465 us           90
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/1000000      83756 us        83333 us            9
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create<6, SeqExec>/10                                0.867 us        0.858 us       746667
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create<6, SeqExec>/20                                 2.72 us         2.73 us       263529
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create<6, SeqExec>/50                                 4.76 us         4.71 us       149333
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create<6, SeqExec>/100                                7.44 us         7.39 us       112000
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create<6, SeqExec>/1000                                127 us          128 us         5600
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create<6, SeqExec>/10000                               927 us          920 us          747
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create<6, SeqExec>/100000                            30104 us        28750 us           25
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create<6, SeqExec>/1000000                          173329 us       167969 us            4
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create<6, ParExec>/10                                 1.69 us         1.69 us       407273
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create<6, ParExec>/20                                 5.34 us         5.02 us       112000
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create<6, ParExec>/50                                 15.0 us         13.2 us        49778
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create<6, ParExec>/100                                25.2 us         20.3 us        40727
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create<6, ParExec>/1000                                168 us          160 us         4480
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create<6, ParExec>/10000                               773 us          711 us         1120
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create<6, ParExec>/100000                            29032 us        28646 us           30
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Create<6, ParExec>/1000000                          114975 us       109375 us            6
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Insert__Bulk<3, SeqExec>/10                          0.893 us        0.889 us       896000
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Insert__Bulk<3, SeqExec>/20                           1.07 us         1.07 us       640000
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Insert__Bulk<3, SeqExec>/50                           1.78 us         1.76 us       373333
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Insert__Bulk<3, SeqExec>/100                          3.35 us         3.25 us       235789
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Insert__Bulk<3, SeqExec>/1000                         78.0 us         76.7 us         8960
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Insert__Bulk<3, SeqExec>/10000                         380 us          375 us         1792
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Insert__Bulk<3, SeqExec>/100000                       6422 us         6417 us          112
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Insert__Bulk<3, SeqExec>/1000000                    229250 us       223958 us            3
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Insert__Bulk<3, ParExec>/10                           1.42 us         1.41 us       497778
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Insert__Bulk<3, ParExec>/20                           1.80 us         1.73 us       407273
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Insert__Bulk<3, ParExec>/50                           3.73 us         3.45 us       203636
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Insert__Bulk<3, ParExec>/100                          6.39 us         6.10 us        89600
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Insert__Bulk<3, ParExec>/1000                         83.1 us         80.2 us         8960
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Insert__Bulk<3, ParExec>/10000                         310 us          293 us         2240
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Insert__Bulk<3, ParExec>/100000                       4965 us         5000 us          100
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Insert__Bulk<3, ParExec>/1000000                    207358 us       208333 us            3
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Insert__RebalanceMode/10                              1.27 us         1.26 us       560000
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Insert__RebalanceMode/20                              3.18 us         3.15 us       213333
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Insert__RebalanceMode/50                              5.55 us         5.62 us       100000
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Insert__RebalanceMode/100                             9.55 us         9.63 us        74667
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Insert__RebalanceMode/1000                            90.9 us         90.7 us         8960
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Insert__RebalanceMode/10000                           1826 us         1801 us          373
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::InsertIntoLeaf/10                                     1.97 us         1.97 us       373333
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::InsertIntoLeaf/20                                     2.98 us         2.98 us       235789
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::InsertIntoLeaf/50                                     7.52 us         7.53 us       112000
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::InsertIntoLeaf/100                                    12.7 us         12.8 us        56000
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::InsertIntoLeaf/1000                                    141 us          141 us         4978
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::InsertIntoLeaf/10000                                  3195 us         3154 us          213
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::InsertUnique/10                                       2.06 us         2.04 us       344615
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::InsertUnique/20                                       4.58 us         4.50 us       149333
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::InsertUnique/50                                       8.35 us         8.37 us        89600
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::InsertUnique/100                                      15.2 us         15.0 us        44800
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::InsertUnique/1000                                      185 us          184 us         4073
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::InsertUnique/10000                                    3006 us         3046 us          236
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Update/10                                             1.21 us         1.20 us       560000 items_per_second=8.33488M/s
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Update/20                                             2.38 us         2.41 us       298667 items_per_second=8.31073M/s
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Update/50                                             6.06 us         6.00 us       112000 items_per_second=8.33488M/s
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Update/100                                            17.3 us         17.4 us        44800 items_per_second=5.7344M/s
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Update/1000                                            730 us          725 us         1120 items_per_second=1.37846M/s
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::Update/10000                                         12969 us        12835 us           56 items_per_second=779.13k/s
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::RangeSearch/100                                        131 ns          132 ns      4977778
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::RangeSearch/1000                                       193 ns          190 ns      3446154
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::RangeSearch/10000                                      312 ns          307 ns      2240000
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::RangeSearch/100000                                     737 ns          739 ns      1120000
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::GetNearestNeighbors/100                              0.920 us        0.907 us       896000
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::GetNearestNeighbors/1000                              1.37 us         1.38 us       497778
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::GetNearestNeighbors/10000                             2.52 us         2.51 us       280000
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::GetNearestNeighbors/100000                            4.08 us         4.08 us       172308
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::GetNearestNeighbors<6>/1000                           4.13 us         4.17 us       172308
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::GetNearestNeighbors<6>/10000                          17.0 us         16.9 us        40727
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::FrustumCulling/1000                                  0.373 us        0.377 us      1947826
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithoutReverseMap::FrustumCulling/10000                                 0.887 us        0.879 us       746667
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create<3, SeqExec>/10                                   0.839 us        0.837 us       896000
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create<3, SeqExec>/20                                    1.60 us         1.57 us       407273
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create<3, SeqExec>/50                                    2.13 us         2.13 us       344615
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create<3, SeqExec>/100                                   3.45 us         3.45 us       203636
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create<3, SeqExec>/1000                                  34.2 us         33.5 us        18667
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create<3, SeqExec>/10000                                  638 us          642 us         1120
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create<3, SeqExec>/100000                               11051 us        11230 us           64
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create<3, SeqExec>/1000000                             149583 us       150000 us            5
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create<3, ParExec>/10                                    1.67 us         1.53 us       407273
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create<3, ParExec>/20                                    2.99 us         2.91 us       263529
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create<3, ParExec>/50                                    10.6 us         7.74 us        74667
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create<3, ParExec>/100                                   16.6 us         14.6 us        40727
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create<3, ParExec>/1000                                  63.5 us         54.4 us        11200
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create<3, ParExec>/10000                                  514 us          516 us         1000
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create<3, ParExec>/100000                                7629 us         7639 us           90
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create<3, ParExec>/1000000                             110663 us       109375 us            7
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/10              0.852 us        0.854 us       896000
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/20               1.59 us         1.57 us       407273
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/50               2.00 us         1.99 us       344615
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/100              3.95 us         4.01 us       179200
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/1000             45.2 us         44.5 us        15448
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/10000             782 us          785 us          896
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/100000          10892 us        10742 us           64
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/1000000        147939 us       148438 us            4
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/10               1.57 us         1.53 us       448000
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/20               3.41 us         3.15 us       203636
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/50               10.0 us         7.95 us        74667
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/100              17.5 us         16.4 us        44800
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/1000             67.6 us         61.4 us        11200
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/10000             511 us          500 us         1000
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/100000           7597 us         7533 us          112
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/1000000        112669 us       111979 us            6
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create<6, SeqExec>/10                                   0.945 us        0.942 us       746667
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create<6, SeqExec>/20                                    2.79 us         2.83 us       248889
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create<6, SeqExec>/50                                    4.77 us         4.81 us       149333
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create<6, SeqExec>/100                                   7.30 us         7.32 us        89600
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create<6, SeqExec>/1000                                   123 us          123 us         5600
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create<6, SeqExec>/10000                                 1002 us         1004 us          747
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create<6, SeqExec>/100000                               27385 us        27644 us           26
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create<6, SeqExec>/1000000                             168316 us       171875 us            3
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create<6, ParExec>/10                                    1.77 us         1.59 us       373333
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create<6, ParExec>/20                                    5.27 us         5.02 us       112000
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create<6, ParExec>/50                                    16.0 us         14.8 us        49778
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create<6, ParExec>/100                                   26.1 us         19.9 us        29867
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create<6, ParExec>/1000                                   152 us          146 us         4480
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create<6, ParExec>/10000                                  636 us          628 us         1120
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create<6, ParExec>/100000                               22014 us        21973 us           32
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Create<6, ParExec>/1000000                             105011 us       104167 us            6
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Insert__Bulk<3, SeqExec>/10                             0.973 us        0.952 us       640000
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Insert__Bulk<3, SeqExec>/20                              1.12 us         1.12 us       640000
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Insert__Bulk<3, SeqExec>/50                              1.86 us         1.88 us       407273
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Insert__Bulk<3, SeqExec>/100                             3.12 us         3.14 us       224000
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Insert__Bulk<3, SeqExec>/1000                            72.3 us         72.5 us        11200
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Insert__Bulk<3, SeqExec>/10000                            393 us          392 us         1792
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Insert__Bulk<3, SeqExec>/100000                          6330 us         6278 us          112
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Insert__Bulk<3, SeqExec>/1000000                       209726 us       208333 us            3
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Insert__Bulk<3, ParExec>/10                              1.41 us         1.38 us       497778
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Insert__Bulk<3, ParExec>/20                              1.90 us         1.74 us       448000
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Insert__Bulk<3, ParExec>/50                              4.29 us         4.01 us       179200
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Insert__Bulk<3, ParExec>/100                             7.65 us         6.56 us       100000
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Insert__Bulk<3, ParExec>/1000                            86.5 us         85.8 us         7467
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Insert__Bulk<3, ParExec>/10000                            326 us          321 us         2240
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Insert__Bulk<3, ParExec>/100000                          5104 us         5156 us          100
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Insert__Bulk<3, ParExec>/1000000                       200716 us       197917 us            3
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Insert__RebalanceMode/10                                 1.55 us         1.53 us       448000
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Insert__RebalanceMode/20                                 3.55 us         3.61 us       203636
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Insert__RebalanceMode/50                                 5.96 us         6.00 us       112000
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Insert__RebalanceMode/100                                10.3 us         10.3 us        64000
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Insert__RebalanceMode/1000                               92.3 us         92.1 us         7467
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Insert__RebalanceMode/10000                              1813 us         1801 us          373
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::InsertIntoLeaf/10                                        2.17 us         2.15 us       320000
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::InsertIntoLeaf/20                                        3.36 us         3.37 us       213333
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::InsertIntoLeaf/50                                        7.66 us         7.67 us        89600
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::InsertIntoLeaf/100                                       13.4 us         13.5 us        49778
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::InsertIntoLeaf/1000                                       142 us          141 us         4978
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::InsertIntoLeaf/10000                                     3322 us         3294 us          204
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::InsertUnique/10                                          2.39 us         2.41 us       298667
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::InsertUnique/20                                          5.06 us         5.16 us       100000
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::InsertUnique/50                                          9.09 us         9.21 us        74667
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::InsertUnique/100                                         16.6 us         16.7 us        44800
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::InsertUnique/1000                                         187 us          184 us         3733
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::InsertUnique/10000                                       3207 us         3209 us          224
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Update/10                                                1.15 us         1.14 us       560000 items_per_second=8.74146M/s
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Update/20                                                2.23 us         2.20 us       298667 items_per_second=9.10223M/s
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Update/50                                                5.52 us         5.44 us       112000 items_per_second=9.18974M/s
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Update/100                                               14.3 us         14.3 us        44800 items_per_second=6.99317M/s
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Update/1000                                               660 us          656 us         1120 items_per_second=1.52511M/s
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::Update/10000                                            10714 us        10742 us           64 items_per_second=930.909k/s
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::RangeSearch/100                                           134 ns          132 ns      4977778
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::RangeSearch/1000                                          190 ns          188 ns      3733333
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::RangeSearch/10000                                         308 ns          307 ns      2240000
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::RangeSearch/100000                                        713 ns          715 ns       896000
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::GetNearestNeighbors/100                                 0.907 us        0.907 us       896000
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::GetNearestNeighbors/1000                                 1.36 us         1.38 us       497778
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::GetNearestNeighbors/10000                                2.58 us         2.57 us       280000
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::GetNearestNeighbors/100000                               4.01 us         3.99 us       172308
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::GetNearestNeighbors<6>/1000                              4.03 us         4.10 us       179200
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::GetNearestNeighbors<6>/10000                             16.4 us         16.5 us        40727
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::FrustumCulling/1000                                     0.363 us        0.360 us      1866667
Benchmarks::DynamicOrthoTreePoint__MinPoint_Regular_WithReverseMap::FrustumCulling/10000                                    0.910 us        0.900 us       746667
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<3, SeqExec>/10                                     0.733 us        0.732 us       896000
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<3, SeqExec>/20                                      1.58 us         1.57 us       448000
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<3, SeqExec>/50                                      2.02 us         1.99 us       344615
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<3, SeqExec>/100                                     3.59 us         3.53 us       194783
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<3, SeqExec>/1000                                    36.8 us         36.8 us        18667
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<3, SeqExec>/10000                                    738 us          732 us          896
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<3, SeqExec>/100000                                 10994 us        11230 us           64
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<3, SeqExec>/1000000                               202532 us       203125 us            4
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<3, ParExec>/10                                      1.47 us         1.44 us       497778
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<3, ParExec>/20                                      3.31 us         2.95 us       248889
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<3, ParExec>/50                                      10.2 us         9.21 us        74667
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<3, ParExec>/100                                     16.6 us         15.1 us        49778
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<3, ParExec>/1000                                    68.3 us         62.8 us         8960
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<3, ParExec>/10000                                    579 us          544 us         1120
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<3, ParExec>/100000                                  8599 us         8542 us           75
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<3, ParExec>/1000000                               144653 us       143750 us            5
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/10                0.734 us        0.732 us       896000
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/20                 1.58 us         1.60 us       448000
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/50                 2.03 us         2.04 us       344615
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/100                4.20 us         4.26 us       172308
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/1000               47.2 us         46.5 us        14452
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/10000               801 us          795 us          747
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/100000            11222 us        11230 us           64
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/1000000          201665 us       203125 us            3
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/10                 1.53 us         1.50 us       448000
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/20                 3.07 us         2.91 us       263529
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/50                 11.3 us         9.52 us        64000
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/100                18.7 us         16.2 us        56000
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/1000               74.8 us         68.0 us         8960
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/10000               584 us          572 us         1120
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/100000             8415 us         8507 us           90
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/1000000          139734 us       140625 us            4
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<6, SeqExec>/10                                     0.853 us        0.858 us       746667
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<6, SeqExec>/20                                      3.26 us         3.22 us       213333
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<6, SeqExec>/50                                      5.83 us         5.86 us       112000
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<6, SeqExec>/100                                     8.84 us         8.89 us        89600
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<6, SeqExec>/1000                                     143 us          145 us         5600
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<6, SeqExec>/10000                                   1062 us         1050 us          640
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<6, SeqExec>/100000                                 38962 us        39474 us           19
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<6, SeqExec>/1000000                               235597 us       234375 us            3
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<6, ParExec>/10                                      1.72 us         1.73 us       407273
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<6, ParExec>/20                                      6.55 us         5.72 us       112000
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<6, ParExec>/50                                      17.0 us         15.3 us        40727
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<6, ParExec>/100                                     25.3 us         23.0 us        29867
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<6, ParExec>/1000                                     167 us          161 us         4073
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<6, ParExec>/10000                                    791 us          785 us          896
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<6, ParExec>/100000                                 30861 us        31250 us           21
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<6, ParExec>/1000000                               154503 us       156250 us            4
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Insert__Bulk<3, SeqExec>/10                               0.900 us        0.900 us       746667
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Insert__Bulk<3, SeqExec>/20                                1.10 us         1.10 us       640000
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Insert__Bulk<3, SeqExec>/50                                1.87 us         1.88 us       373333
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Insert__Bulk<3, SeqExec>/100                               3.18 us         3.21 us       224000
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Insert__Bulk<3, SeqExec>/1000                              89.2 us         90.0 us         7467
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Insert__Bulk<3, SeqExec>/10000                              439 us          439 us         1600
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Insert__Bulk<3, SeqExec>/100000                            7127 us         7115 us          112
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Insert__Bulk<3, SeqExec>/1000000                         288095 us       291667 us            3
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Insert__Bulk<3, ParExec>/10                                1.76 us         1.76 us       407273
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Insert__Bulk<3, ParExec>/20                                2.41 us         2.36 us       344615
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Insert__Bulk<3, ParExec>/50                                5.22 us         4.81 us       172308
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Insert__Bulk<3, ParExec>/100                               8.86 us         7.95 us        74667
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Insert__Bulk<3, ParExec>/1000                               110 us          110 us         6400
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Insert__Bulk<3, ParExec>/10000                              391 us          385 us         1867
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Insert__Bulk<3, ParExec>/100000                            6513 us         6557 us          112
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Insert__Bulk<3, ParExec>/1000000                         264971 us       265625 us            3
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Insert__RebalanceMode/10                                   1.34 us         1.34 us       560000
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Insert__RebalanceMode/20                                   3.54 us         3.53 us       203636
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Insert__RebalanceMode/50                                   6.36 us         6.28 us       112000
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Insert__RebalanceMode/100                                  11.4 us         11.5 us        64000
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Insert__RebalanceMode/1000                                  119 us          120 us         5600
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Insert__RebalanceMode/10000                                2159 us         2148 us          320
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::InsertIntoLeaf/10                                          2.02 us         1.99 us       344615
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::InsertIntoLeaf/20                                          3.34 us         3.30 us       203636
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::InsertIntoLeaf/50                                          8.28 us         8.37 us        89600
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::InsertIntoLeaf/100                                         15.3 us         15.3 us        44800
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::InsertIntoLeaf/1000                                         225 us          225 us         3200
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::InsertIntoLeaf/10000                                       4529 us         4492 us          160
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::InsertUnique/10                                            2.14 us         2.18 us       344615
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::InsertUnique/20                                            4.96 us         5.00 us       100000
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::InsertUnique/50                                            9.38 us         9.42 us        74667
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::InsertUnique/100                                           17.1 us         16.7 us        37333
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::InsertUnique/1000                                           213 us          210 us         3200
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::InsertUnique/10000                                         3352 us         3374 us          213
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Update/10                                                  1.27 us         1.26 us       560000 items_per_second=7.96444M/s
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Update/20                                                  2.35 us         2.35 us       298667 items_per_second=8.49542M/s
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Update/50                                                  5.45 us         5.44 us       112000 items_per_second=9.18974M/s
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Update/100                                                 14.3 us         14.3 us        44800 items_per_second=6.99317M/s
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Update/1000                                                 634 us          628 us         1120 items_per_second=1.59289M/s
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::Update/10000                                              10736 us        10742 us           64 items_per_second=930.909k/s
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::RangeSearch/100                                             143 ns          140 ns      4480000
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::RangeSearch/1000                                            182 ns          180 ns      3733333
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::RangeSearch/10000                                           303 ns          301 ns      2488889
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::RangeSearch/100000                                          597 ns          600 ns      1120000
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::GetNearestNeighbors/100                                   0.892 us        0.889 us       896000
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::GetNearestNeighbors/1000                                   1.25 us         1.26 us       560000
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::GetNearestNeighbors/10000                                  2.16 us         2.20 us       320000
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::GetNearestNeighbors/100000                                 3.67 us         3.68 us       186667
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::GetNearestNeighbors<6>/1000                                3.62 us         3.61 us       194783
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::GetNearestNeighbors<6>/10000                               14.5 us         14.1 us        49778
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::FrustumCulling/1000                                       0.364 us        0.369 us      1947826
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithoutReverseMap::FrustumCulling/10000                                      0.889 us        0.889 us       896000
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create<3, SeqExec>/10                                        0.780 us        0.785 us       896000
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create<3, SeqExec>/20                                         1.64 us         1.61 us       407273
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create<3, SeqExec>/50                                         2.17 us         2.15 us       320000
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create<3, SeqExec>/100                                        3.73 us         3.75 us       179200
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create<3, SeqExec>/1000                                       37.5 us         37.7 us        18667
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create<3, SeqExec>/10000                                       747 us          750 us          896
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create<3, SeqExec>/100000                                    10333 us        10254 us           64
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create<3, SeqExec>/1000000                                  213353 us       213542 us            3
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create<3, ParExec>/10                                         1.50 us         1.46 us       448000
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create<3, ParExec>/20                                         3.20 us         2.85 us       235789
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create<3, ParExec>/50                                         9.57 us         8.72 us        89600
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create<3, ParExec>/100                                        16.9 us         13.3 us        44800
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create<3, ParExec>/1000                                       67.2 us         64.2 us        11200
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create<3, ParExec>/10000                                       577 us          530 us         1120
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create<3, ParExec>/100000                                     8219 us         8333 us           90
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create<3, ParExec>/1000000                                  157238 us       156250 us            4
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/10                   0.791 us        0.774 us       746667
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/20                    1.65 us         1.65 us       407273
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/50                    2.10 us         2.09 us       344615
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/100                   4.28 us         4.30 us       160000
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/1000                  48.1 us         47.6 us        14452
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/10000                  796 us          802 us          896
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/100000               11814 us        11719 us           56
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/1000000             216388 us       218750 us            3
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/10                    1.51 us         1.50 us       448000
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/20                    3.18 us         3.05 us       235789
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/50                    9.79 us         7.95 us        74667
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/100                   17.8 us         14.2 us        40727
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/1000                  73.7 us         69.8 us         8960
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/10000                  593 us          586 us         1120
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/100000                8148 us         8160 us           90
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/1000000             147267 us       144531 us            4
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create<6, SeqExec>/10                                        0.907 us        0.879 us       746667
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create<6, SeqExec>/20                                         3.42 us         3.44 us       213333
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create<6, SeqExec>/50                                         6.04 us         6.09 us       100000
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create<6, SeqExec>/100                                        9.18 us         9.00 us        74667
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create<6, SeqExec>/1000                                        141 us          142 us         5600
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create<6, SeqExec>/10000                                      1077 us         1088 us          747
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create<6, SeqExec>/100000                                    42624 us        41667 us           18
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create<6, SeqExec>/1000000                                  255236 us       255208 us            3
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create<6, ParExec>/10                                         1.69 us         1.63 us       497778
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create<6, ParExec>/20                                         6.60 us         6.14 us       112000
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create<6, ParExec>/50                                         17.0 us         15.3 us        44800
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create<6, ParExec>/100                                        24.6 us         21.8 us        28000
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create<6, ParExec>/1000                                        174 us          173 us         4073
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create<6, ParExec>/10000                                       805 us          750 us          896
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create<6, ParExec>/100000                                    31356 us        31250 us           22
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Create<6, ParExec>/1000000                                  171263 us       171875 us            4
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Insert__Bulk<3, SeqExec>/10                                   1.01 us         1.00 us       640000
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Insert__Bulk<3, SeqExec>/20                                   1.17 us         1.17 us       560000
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Insert__Bulk<3, SeqExec>/50                                   2.03 us         2.04 us       344615
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Insert__Bulk<3, SeqExec>/100                                  3.49 us         3.45 us       203636
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Insert__Bulk<3, SeqExec>/1000                                 91.3 us         92.1 us         7467
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Insert__Bulk<3, SeqExec>/10000                                 460 us          465 us         1545
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Insert__Bulk<3, SeqExec>/100000                               7372 us         7292 us           90
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Insert__Bulk<3, SeqExec>/1000000                            300937 us       304688 us            2
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Insert__Bulk<3, ParExec>/10                                   1.79 us         1.80 us       407273
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Insert__Bulk<3, ParExec>/20                                   2.44 us         2.30 us       298667
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Insert__Bulk<3, ParExec>/50                                   5.52 us         5.16 us       112000
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Insert__Bulk<3, ParExec>/100                                  10.0 us         9.24 us        89600
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Insert__Bulk<3, ParExec>/1000                                  114 us          112 us         5600
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Insert__Bulk<3, ParExec>/10000                                 413 us          402 us         1867
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Insert__Bulk<3, ParExec>/100000                               6726 us         6424 us           90
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Insert__Bulk<3, ParExec>/1000000                            283865 us       281250 us            3
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Insert__RebalanceMode/10                                      1.70 us         1.69 us       407273
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Insert__RebalanceMode/20                                      4.02 us         3.99 us       172308
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Insert__RebalanceMode/50                                      6.96 us         6.98 us        89600
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Insert__RebalanceMode/100                                     12.4 us         12.6 us        56000
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Insert__RebalanceMode/1000                                     123 us          125 us         6400
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Insert__RebalanceMode/10000                                   2246 us         2247 us          299
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::InsertIntoLeaf/10                                             2.33 us         2.30 us       298667
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::InsertIntoLeaf/20                                             3.80 us         3.85 us       186667
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::InsertIntoLeaf/50                                             8.94 us         9.00 us        74667
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::InsertIntoLeaf/100                                            16.1 us         16.0 us        44800
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::InsertIntoLeaf/1000                                            228 us          225 us         2987
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::InsertIntoLeaf/10000                                          4460 us         4492 us          160
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::InsertUnique/10                                               2.54 us         2.55 us       263529
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::InsertUnique/20                                               5.49 us         5.44 us       112000
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::InsertUnique/50                                               10.1 us         10.0 us        74667
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::InsertUnique/100                                              18.3 us         18.4 us        37333
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::InsertUnique/1000                                              219 us          220 us         2987
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::InsertUnique/10000                                            3485 us         3446 us          195
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Update/10                                                     1.31 us         1.31 us       560000 items_per_second=7.62553M/s
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Update/20                                                     2.51 us         2.51 us       280000 items_per_second=7.96444M/s
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Update/50                                                     6.39 us         6.28 us        89600 items_per_second=7.96444M/s
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Update/100                                                    17.5 us         17.6 us        40727 items_per_second=5.66637M/s
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Update/1000                                                    585 us          586 us         1120 items_per_second=1.70667M/s
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::Update/10000                                                 11596 us        11562 us           50 items_per_second=864.865k/s
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::RangeSearch/100                                                131 ns          129 ns      4977778
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::RangeSearch/1000                                               181 ns          180 ns      3733333
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::RangeSearch/10000                                              285 ns          289 ns      2488889
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::RangeSearch/100000                                             602 ns          600 ns      1120000
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::GetNearestNeighbors/100                                      0.875 us        0.858 us       746667
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::GetNearestNeighbors/1000                                      1.24 us         1.26 us       560000
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::GetNearestNeighbors/10000                                     2.22 us         2.22 us       344615
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::GetNearestNeighbors/100000                                    3.62 us         3.69 us       194783
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::GetNearestNeighbors<6>/1000                                   3.43 us         3.37 us       194783
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::GetNearestNeighbors<6>/10000                                  13.7 us         13.5 us        49778
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::FrustumCulling/1000                                          0.365 us        0.361 us      1947826
Benchmarks::DynamicOrthoTreePoint__MBR_Regular_WithReverseMap::FrustumCulling/10000                                         0.894 us        0.900 us       746667
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<3, SeqExec>/10                                      0.700 us        0.698 us       896000
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<3, SeqExec>/20                                       1.97 us         1.99 us       344615
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<3, SeqExec>/50                                       2.40 us         2.40 us       280000
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<3, SeqExec>/100                                      5.31 us         5.31 us       100000
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<3, SeqExec>/1000                                     51.2 us         51.6 us        10000
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<3, SeqExec>/10000                                     724 us          732 us          896
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<3, SeqExec>/100000                                   8751 us         8750 us           75
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<3, SeqExec>/1000000                                116245 us       117188 us            6
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<3, ParExec>/10                                       1.36 us         1.34 us       560000
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<3, ParExec>/20                                       3.72 us         3.68 us       186667
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<3, ParExec>/50                                       7.83 us         7.32 us        89600
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<3, ParExec>/100                                      15.4 us         14.6 us        44800
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<3, ParExec>/1000                                      100 us         87.2 us         8960
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<3, ParExec>/10000                                     595 us          558 us         1120
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<3, ParExec>/100000                                   5101 us         5000 us          100
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<3, ParExec>/1000000                                 54918 us        53977 us           11
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/10                 0.723 us        0.715 us       896000
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/20                  2.04 us         2.04 us       344615
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/50                  2.47 us         2.46 us       280000
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/100                 5.45 us         5.44 us       112000
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/1000                46.5 us         47.1 us        14933
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/10000                694 us          680 us          896
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/100000              8890 us         8958 us           75
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/1000000           113248 us       114583 us            6
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/10                  1.34 us         1.31 us       560000
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/20                  3.93 us         3.81 us       172308
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/50                  8.13 us         7.67 us        89600
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/100                 16.2 us         15.3 us        44800
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/1000                 104 us         92.1 us         7467
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/10000                559 us          516 us         1000
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/100000              5170 us         5156 us          100
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/1000000            58892 us        57812 us           10
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<6, SeqExec>/10                                      0.795 us        0.802 us       896000
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<6, SeqExec>/20                                       4.38 us         4.30 us       160000
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<6, SeqExec>/50                                       7.30 us         7.15 us        89600
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<6, SeqExec>/100                                      11.9 us         12.0 us        56000
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<6, SeqExec>/1000                                      110 us          110 us         6400
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<6, SeqExec>/10000                                    1026 us         1025 us          747
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<6, SeqExec>/100000                                  19752 us        19761 us           34
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<6, SeqExec>/1000000                                163348 us       164062 us            4
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<6, ParExec>/10                                       1.56 us         1.49 us       640000
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<6, ParExec>/20                                       6.95 us         6.56 us       112000
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<6, ParExec>/50                                       17.0 us         16.0 us        44800
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<6, ParExec>/100                                      23.8 us         21.3 us        34462
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<6, ParExec>/1000                                      152 us          151 us         4978
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<6, ParExec>/10000                                     667 us          642 us         1120
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<6, ParExec>/100000                                  10472 us        10417 us           75
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::Create<6, ParExec>/1000000                                 60038 us        61080 us           11
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::RangeSearch/100                                              141 ns          141 ns      4977778
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::RangeSearch/1000                                             176 ns          173 ns      4072727
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::RangeSearch/10000                                            265 ns          261 ns      2635294
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::RangeSearch/100000                                           498 ns          500 ns      1000000
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::GetNearestNeighbors/100                                    0.876 us        0.889 us       896000
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::GetNearestNeighbors/1000                                    1.19 us         1.20 us       640000
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::GetNearestNeighbors/10000                                   1.93 us         1.93 us       373333
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::GetNearestNeighbors/100000                                  3.00 us         3.00 us       224000
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::GetNearestNeighbors<6>/1000                                 3.05 us         3.07 us       224000
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::GetNearestNeighbors<6>/10000                                11.1 us         11.2 us        64000
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::FrustumCulling/1000                                        0.347 us        0.345 us      1947826
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithoutReverseMap::FrustumCulling/10000                                       0.854 us        0.854 us       896000
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create<3, SeqExec>/10                                         0.694 us        0.698 us      1120000
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create<3, SeqExec>/20                                          1.98 us         1.97 us       373333
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create<3, SeqExec>/50                                          2.38 us         2.41 us       298667
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create<3, SeqExec>/100                                         5.32 us         5.30 us       112000
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create<3, SeqExec>/1000                                        51.1 us         50.2 us        11200
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create<3, SeqExec>/10000                                        727 us          739 us         1120
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create<3, SeqExec>/100000                                      8707 us         8750 us           75
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create<3, SeqExec>/1000000                                   112886 us       111979 us            6
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create<3, ParExec>/10                                          1.37 us         1.32 us       497778
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create<3, ParExec>/20                                          3.86 us         3.69 us       194783
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create<3, ParExec>/50                                          8.14 us         7.85 us        89600
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create<3, ParExec>/100                                         15.9 us         14.0 us        56000
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create<3, ParExec>/1000                                         100 us         85.8 us         7467
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create<3, ParExec>/10000                                        592 us          544 us         1120
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create<3, ParExec>/100000                                      5278 us         5162 us          112
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create<3, ParExec>/1000000                                    56275 us        55398 us           11
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/10                    0.709 us        0.698 us       896000
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/20                     2.08 us         2.09 us       344615
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/50                     2.53 us         2.49 us       263529
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/100                    5.55 us         5.62 us       100000
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/1000                   47.4 us         46.5 us        14452
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/10000                   701 us          698 us          896
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/100000                 9208 us         9375 us           75
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/1000000              122221 us       122396 us            6
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/10                     1.38 us         1.35 us       497778
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/20                     4.11 us         3.90 us       172308
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/50                     8.59 us         7.95 us        74667
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/100                    16.0 us         14.2 us        56000
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/1000                    103 us         90.0 us         7467
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/10000                   557 us          516 us         1000
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/100000                 5190 us         5156 us          100
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/1000000               57075 us        56250 us           10
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create<6, SeqExec>/10                                         0.796 us        0.802 us       896000
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create<6, SeqExec>/20                                          4.36 us         4.30 us       160000
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create<6, SeqExec>/50                                          7.26 us         7.25 us       112000
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create<6, SeqExec>/100                                         11.9 us         12.0 us        56000
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create<6, SeqExec>/1000                                         109 us          110 us         6400
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create<6, SeqExec>/10000                                       1014 us         1025 us          747
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create<6, SeqExec>/100000                                     19133 us        19426 us           37
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create<6, SeqExec>/1000000                                   158150 us       160156 us            4
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create<6, ParExec>/10                                          1.55 us         1.54 us       497778
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create<6, ParExec>/20                                          6.53 us         5.93 us        89600
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create<6, ParExec>/50                                          16.3 us         14.3 us        44800
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create<6, ParExec>/100                                         27.5 us         24.4 us        32000
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create<6, ParExec>/1000                                         152 us          132 us         4978
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create<6, ParExec>/10000                                        664 us          628 us         1120
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create<6, ParExec>/100000                                     10365 us        10417 us           75
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::Create<6, ParExec>/1000000                                    63087 us        62500 us           11
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::RangeSearch/100                                                 140 ns          141 ns      4977778
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::RangeSearch/1000                                                175 ns          176 ns      4072727
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::RangeSearch/10000                                               261 ns          261 ns      2635294
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::RangeSearch/100000                                              474 ns          476 ns      1445161
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::GetNearestNeighbors/100                                       0.866 us        0.872 us       896000
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::GetNearestNeighbors/1000                                       1.19 us         1.17 us       560000
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::GetNearestNeighbors/10000                                      1.95 us         1.97 us       373333
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::GetNearestNeighbors/100000                                     2.95 us         2.98 us       235789
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::GetNearestNeighbors<6>/1000                                    3.03 us         3.00 us       224000
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::GetNearestNeighbors<6>/10000                                   11.1 us         11.2 us        64000
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::FrustumCulling/1000                                           0.347 us        0.345 us      1947826
Benchmarks::StaticOrthoTreePoint__MBR_Regular_WithReverseMap::FrustumCulling/10000                                          0.862 us        0.854 us       896000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create<3, SeqExec>/10                                  0.920 us        0.924 us       896000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create<3, SeqExec>/20                                   1.45 us         1.44 us       497778
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create<3, SeqExec>/50                                   2.45 us         2.46 us       280000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create<3, SeqExec>/100                                  4.72 us         4.71 us       149333
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create<3, SeqExec>/1000                                 38.1 us         38.5 us        18667
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create<3, SeqExec>/10000                                 575 us          586 us         1120
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create<3, SeqExec>/100000                               6494 us         6417 us          112
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create<3, SeqExec>/1000000                             73584 us        74653 us            9
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create<3, ParExec>/10                                   1.83 us         1.72 us       373333
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create<3, ParExec>/20                                   3.39 us         2.79 us       224000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create<3, ParExec>/50                                   13.3 us         11.9 us        74667
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create<3, ParExec>/100                                  24.2 us         19.4 us        29867
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create<3, ParExec>/1000                                 72.9 us         64.1 us        10000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create<3, ParExec>/10000                                 366 us          361 us         1948
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create<3, ParExec>/100000                               2950 us         2913 us          236
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create<3, ParExec>/1000000                             32999 us        33594 us           20
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/10             0.886 us        0.879 us       746667
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/20              1.43 us         1.43 us       448000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/50              3.01 us         2.98 us       235789
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/100             6.52 us         6.56 us       112000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/1000            45.9 us         45.0 us        14933
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/10000            632 us          628 us         1120
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/100000          7022 us         6975 us          112
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/1000000        79062 us        78125 us            9
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/10              1.72 us         1.64 us       448000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/20              3.18 us         2.67 us       263529
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/50              10.6 us         7.85 us        89600
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/100             22.8 us         20.5 us        37333
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/1000            75.5 us         64.5 us         8960
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/10000            375 us          353 us         1948
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/100000          2959 us         2913 us          236
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/1000000        33428 us        33594 us           20
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Insert__Bulk<3, SeqExec>/10                            0.994 us         1.00 us       746667
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Insert__Bulk<3, SeqExec>/20                             1.50 us         1.51 us       497778
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Insert__Bulk<3, SeqExec>/50                             2.83 us         2.83 us       248889
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Insert__Bulk<3, SeqExec>/100                            4.68 us         4.60 us       149333
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Insert__Bulk<3, SeqExec>/1000                           47.8 us         48.1 us        14933
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Insert__Bulk<3, SeqExec>/10000                           602 us          600 us         1120
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Insert__Bulk<3, SeqExec>/100000                         7225 us         7254 us          112
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Insert__Bulk<3, SeqExec>/1000000                       76201 us        76389 us            9
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Insert__Bulk<3, ParExec>/10                             1.51 us         1.46 us       448000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Insert__Bulk<3, ParExec>/20                             2.67 us         2.59 us       320000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Insert__Bulk<3, ParExec>/50                             6.04 us         5.86 us       112000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Insert__Bulk<3, ParExec>/100                            9.51 us         8.37 us        89600
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Insert__Bulk<3, ParExec>/1000                           53.5 us         53.0 us        11200
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Insert__Bulk<3, ParExec>/10000                           459 us          460 us         1493
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Insert__Bulk<3, ParExec>/100000                         5084 us         5162 us          112
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Insert__Bulk<3, ParExec>/1000000                       55367 us        54688 us           10
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::InsertToLeaf/10                                        0.340 us        0.344 us      2133333
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::InsertToLeaf/20                                        0.340 us        0.338 us      2036364
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::InsertToLeaf/50                                        0.339 us        0.344 us      2133333
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::InsertToLeaf/100                                       0.340 us        0.338 us      2036364
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::InsertToLeaf/1000                                      0.340 us        0.344 us      2133333
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::InsertToLeaf/10000                                     0.339 us        0.338 us      2036364
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Insert__RebalanceMode/10                                1.32 us         1.32 us       497778
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Insert__RebalanceMode/20                                3.20 us         3.21 us       224000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Insert__RebalanceMode/50                                5.22 us         5.31 us       100000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Insert__RebalanceMode/100                               10.7 us         10.7 us        74667
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Insert__RebalanceMode/1000                              89.9 us         90.0 us         7467
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Insert__RebalanceMode/10000                             1131 us         1147 us          640
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Update/10                                               1.27 us         1.26 us       560000 items_per_second=7.96444M/s
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Update/20                                               2.27 us         2.29 us       320000 items_per_second=8.71489M/s
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Update/50                                               5.42 us         5.44 us       112000 items_per_second=9.18974M/s
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Update/100                                              10.4 us         10.5 us        64000 items_per_second=9.52558M/s
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Update/1000                                              118 us          117 us         5600 items_per_second=8.53333M/s
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Update/10000                                            1811 us         1801 us          373 items_per_second=5.55163M/s
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::PickSearch/100                                           166 ns          165 ns      4072727
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::PickSearch/1000                                          200 ns          199 ns      3446154
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::PickSearch/10000                                         718 ns          715 ns       896000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::PickSearch/100000                                       7510 ns         7499 ns        89600
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::RangeSearch/100                                          113 ns          112 ns      6400000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::RangeSearch/1000                                         132 ns          132 ns      4977778
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::RangeSearch/10000                                        769 ns          767 ns       896000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::RangeSearch/100000                                      8147 ns         8196 ns        89600
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::FrustumCulling/1000                                    0.246 us        0.246 us      2800000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::FrustumCulling/10000                                    1.63 us         1.61 us       407273
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::CollisionDetection<SeqExec>/100                         3.82 us         3.85 us       186667
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::CollisionDetection<SeqExec>/1000                        76.4 us         75.0 us         8960
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::CollisionDetection<SeqExec>/10000                       3919 us         3906 us          172
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::CollisionDetection<SeqExec>/100000                    104264 us       104167 us            6
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::CollisionDetection<ParExec>/100                         4.20 us         4.14 us       165926
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::CollisionDetection<ParExec>/1000                        77.3 us         76.7 us         8960
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::CollisionDetection<ParExec>/10000                       1187 us          994 us          896
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::CollisionDetection<ParExec>/100000                     39777 us        24554 us           28
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::CollisionDetection__WithOtherTree/100                   12.2 us         12.0 us        56000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::CollisionDetection__WithOtherTree/1000                  97.1 us         98.3 us         7467
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::CollisionDetection__WithOtherTree/10000                 1884 us         1885 us          373
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::CollisionDetection__WithOtherTree/100000               44717 us        44118 us           17
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::RayIntersectedFirst/100                                0.504 us        0.500 us      1000000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::RayIntersectedFirst/1000                                1.18 us         1.17 us       560000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::RayIntersectedFirst/10000                               5.57 us         5.58 us       112000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::RayIntersectedFirst/100000                              60.5 us         61.4 us        11200
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::RayIntersectedAll/100                                  0.454 us        0.455 us      1544828
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::RayIntersectedAll/1000                                  1.19 us         1.20 us       640000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::RayIntersectedAll/10000                                 6.13 us         6.14 us       112000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::RayIntersectedAll/100000                                76.5 us         75.0 us         8960
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create<3, SeqExec>/10                                     1.99 us         1.99 us       344615
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create<3, SeqExec>/20                                     1.37 us         1.40 us       560000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create<3, SeqExec>/50                                     2.23 us         2.20 us       298667
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create<3, SeqExec>/100                                    4.86 us         4.74 us       112000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create<3, SeqExec>/1000                                   43.0 us         43.0 us        16000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create<3, SeqExec>/10000                                   645 us          642 us         1120
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create<3, SeqExec>/100000                                 8474 us         8507 us           90
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create<3, SeqExec>/1000000                              100331 us       100446 us            7
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create<3, ParExec>/10                                     1.84 us         1.84 us       373333
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create<3, ParExec>/20                                     2.98 us         2.89 us       248889
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create<3, ParExec>/50                                     10.9 us         9.42 us        74667
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create<3, ParExec>/100                                    18.0 us         17.4 us        44800
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create<3, ParExec>/1000                                   75.5 us         72.5 us        11200
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create<3, ParExec>/10000                                   453 us          445 us         1545
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create<3, ParExec>/100000                                 4705 us         4741 us          145
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create<3, ParExec>/1000000                               58063 us        57812 us           10
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/10                2.04 us         2.05 us       320000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/20                1.36 us         1.37 us       560000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/50                2.80 us         2.83 us       248889
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/100               6.66 us         6.70 us       112000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/1000              50.4 us         50.2 us        11200
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/10000              694 us          698 us          896
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/100000            8885 us         8854 us           90
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/1000000         103914 us       104167 us            6
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/10                1.95 us         1.88 us       373333
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/20                2.79 us         2.70 us       248889
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/50                9.97 us         9.21 us        74667
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/100               18.4 us         18.0 us        40727
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/1000              78.2 us         75.0 us         8960
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/10000              454 us          417 us         1723
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/100000            5006 us         5000 us          100
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/1000000          60359 us        59659 us           11
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Insert__Bulk<3, SeqExec>/10                              0.931 us        0.921 us       746667
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Insert__Bulk<3, SeqExec>/20                               1.40 us         1.41 us       497778
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Insert__Bulk<3, SeqExec>/50                               2.53 us         2.51 us       280000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Insert__Bulk<3, SeqExec>/100                              4.05 us         4.08 us       172308
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Insert__Bulk<3, SeqExec>/1000                             42.7 us         42.4 us        16593
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Insert__Bulk<3, SeqExec>/10000                             593 us          594 us         1000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Insert__Bulk<3, SeqExec>/100000                           7625 us         7639 us           90
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Insert__Bulk<3, SeqExec>/1000000                         82822 us        82589 us            7
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Insert__Bulk<3, ParExec>/10                               1.43 us         1.43 us       448000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Insert__Bulk<3, ParExec>/20                               2.40 us         2.35 us       298667
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Insert__Bulk<3, ParExec>/50                               5.56 us         5.31 us       100000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Insert__Bulk<3, ParExec>/100                              12.1 us         10.5 us        74667
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Insert__Bulk<3, ParExec>/1000                             55.8 us         56.2 us        10000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Insert__Bulk<3, ParExec>/10000                             498 us          488 us         1120
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Insert__Bulk<3, ParExec>/100000                           5945 us         5999 us          112
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Insert__Bulk<3, ParExec>/1000000                         66133 us        65972 us            9
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::InsertToLeaf/10                                          0.336 us        0.337 us      2133333
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::InsertToLeaf/20                                          0.335 us        0.330 us      2036364
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::InsertToLeaf/50                                          0.335 us        0.337 us      2133333
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::InsertToLeaf/100                                         0.334 us        0.330 us      2036364
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::InsertToLeaf/1000                                        0.335 us        0.337 us      2133333
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::InsertToLeaf/10000                                       0.342 us        0.344 us      2133333
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Insert__RebalanceMode/10                                  1.31 us         1.31 us       560000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Insert__RebalanceMode/20                                  3.01 us         3.00 us       224000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Insert__RebalanceMode/50                                  5.11 us         5.16 us       100000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Insert__RebalanceMode/100                                 11.4 us         11.5 us        64000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Insert__RebalanceMode/1000                                 112 us          112 us         6400
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Insert__RebalanceMode/10000                               1426 us         1443 us          498
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Update/10                                                 1.31 us         1.34 us       560000 items_per_second=7.46667M/s
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Update/20                                                 2.21 us         2.25 us       320000 items_per_second=8.90435M/s
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Update/50                                                 5.20 us         5.31 us       100000 items_per_second=9.41176M/s
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Update/100                                                10.3 us         10.3 us        74667 items_per_second=9.75242M/s
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Update/1000                                                124 us          123 us         5600 items_per_second=8.14545M/s
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Update/10000                                              1783 us         1759 us          373 items_per_second=5.68381M/s
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::PickSearch/100                                             196 ns          195 ns      3446154
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::PickSearch/1000                                            228 ns          229 ns      3200000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::PickSearch/10000                                           406 ns          405 ns      1659259
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::PickSearch/100000                                          758 ns          750 ns       896000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::RangeSearch/100                                            130 ns          131 ns      5600000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::RangeSearch/1000                                           201 ns          199 ns      3446154
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::RangeSearch/10000                                          760 ns          767 ns       896000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::RangeSearch/100000                                        7994 ns         8022 ns        89600
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::FrustumCulling/1000                                      0.198 us        0.199 us      3446154
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::FrustumCulling/10000                                     0.234 us        0.230 us      2986667
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::CollisionDetection<SeqExec>/100                           3.87 us         3.92 us       179200
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::CollisionDetection<SeqExec>/1000                          68.4 us         68.0 us         8960
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::CollisionDetection<SeqExec>/10000                         3431 us         3447 us          204
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::CollisionDetection<SeqExec>/100000                       99519 us        98214 us            7
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::CollisionDetection<ParExec>/100                           4.18 us         4.14 us       165926
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::CollisionDetection<ParExec>/1000                          67.2 us         67.0 us        11200
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::CollisionDetection<ParExec>/10000                          886 us          600 us         1120
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::CollisionDetection<ParExec>/100000                       35476 us        28646 us           30
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::CollisionDetection__WithOtherTree/100                     15.3 us         15.0 us        44800
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::CollisionDetection__WithOtherTree/1000                     107 us          107 us         6400
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::CollisionDetection__WithOtherTree/10000                   3305 us         3278 us          224
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::CollisionDetection__WithOtherTree/100000                 84215 us        84821 us            7
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::RayIntersectedFirst/100                                   1.88 us         1.88 us       373333
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::RayIntersectedFirst/1000                                  2.19 us         2.15 us       320000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::RayIntersectedFirst/10000                                 3.79 us         3.77 us       186667
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::RayIntersectedFirst/100000                                7.54 us         7.67 us        89600
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::RayIntersectedAll/100                                    0.536 us        0.547 us      1000000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::RayIntersectedAll/1000                                   0.746 us        0.750 us       896000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::RayIntersectedAll/10000                                   1.91 us         1.93 us       373333
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::RayIntersectedAll/100000                                  8.12 us         8.16 us        74667
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create<3, SeqExec>/10                                       0.846 us        0.837 us       746667
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create<3, SeqExec>/20                                        1.49 us         1.50 us       448000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create<3, SeqExec>/50                                        2.56 us         2.57 us       280000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create<3, SeqExec>/100                                       5.25 us         5.16 us       112000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create<3, SeqExec>/1000                                      43.2 us         43.0 us        16000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create<3, SeqExec>/10000                                      644 us          642 us         1120
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create<3, SeqExec>/100000                                    7374 us         7394 us          112
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create<3, SeqExec>/1000000                                 120629 us       119792 us            6
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create<3, ParExec>/10                                        1.69 us         1.64 us       448000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create<3, ParExec>/20                                        2.94 us         2.64 us       248889
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create<3, ParExec>/50                                        12.3 us         10.9 us        74667
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create<3, ParExec>/100                                       25.1 us         24.1 us        29867
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create<3, ParExec>/1000                                      80.3 us         76.7 us        11200
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create<3, ParExec>/10000                                      442 us          439 us         1600
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create<3, ParExec>/100000                                    3686 us         3593 us          187
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create<3, ParExec>/1000000                                  77915 us        78125 us           11
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/10                  0.847 us        0.854 us       896000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/20                   1.47 us         1.46 us       448000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/50                   3.23 us         3.22 us       213333
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/100                  7.31 us         7.32 us        89600
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/1000                 52.0 us         51.6 us        11200
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/10000                 712 us          711 us         1120
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/100000               7775 us         7639 us           90
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/1000000            121973 us       122396 us            6
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/10                   1.73 us         1.57 us       407273
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/20                   2.93 us         2.58 us       235789
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/50                   10.7 us         9.42 us        74667
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/100                  22.5 us         20.9 us        34462
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/1000                 84.0 us         78.1 us        10000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/10000                 446 us          444 us         1723
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/100000               3597 us         3593 us          187
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/1000000             71193 us        71181 us            9
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Insert__Bulk<3, SeqExec>/10                                  2.16 us         2.15 us       320000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Insert__Bulk<3, SeqExec>/20                                  2.84 us         2.89 us       248889
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Insert__Bulk<3, SeqExec>/50                                  5.62 us         5.58 us       112000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Insert__Bulk<3, SeqExec>/100                                 7.92 us         7.85 us        89600
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Insert__Bulk<3, SeqExec>/1000                                62.1 us         62.5 us        10000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Insert__Bulk<3, SeqExec>/10000                                762 us          767 us          896
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Insert__Bulk<3, SeqExec>/100000                              9572 us         9583 us           75
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Insert__Bulk<3, SeqExec>/1000000                           129933 us       130208 us            6
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Insert__Bulk<3, ParExec>/10                                  2.41 us         2.35 us       298667
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Insert__Bulk<3, ParExec>/20                                  3.69 us         3.26 us       186667
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Insert__Bulk<3, ParExec>/50                                  8.60 us         8.20 us        89600
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Insert__Bulk<3, ParExec>/100                                 13.7 us         12.0 us        56000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Insert__Bulk<3, ParExec>/1000                                73.5 us         73.2 us         8960
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Insert__Bulk<3, ParExec>/10000                                646 us          628 us         1120
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Insert__Bulk<3, ParExec>/100000                              7951 us         7465 us           90
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Insert__Bulk<3, ParExec>/1000000                           111937 us       111979 us            6
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::InsertToLeaf/10                                             0.288 us        0.285 us      2357895
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::InsertToLeaf/20                                             0.288 us        0.285 us      2357895
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::InsertToLeaf/50                                             0.288 us        0.285 us      2357895
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::InsertToLeaf/100                                            0.288 us        0.289 us      2488889
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::InsertToLeaf/1000                                           0.288 us        0.285 us      2357895
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::InsertToLeaf/10000                                          0.288 us        0.289 us      2488889
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Insert__RebalanceMode/10                                     1.35 us         1.35 us       497778
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Insert__RebalanceMode/20                                     3.45 us         3.45 us       203636
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Insert__RebalanceMode/50                                     5.98 us         6.00 us       112000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Insert__RebalanceMode/100                                    12.6 us         12.6 us        56000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Insert__RebalanceMode/1000                                    116 us          117 us         6400
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Insert__RebalanceMode/10000                                  1370 us         1360 us          448
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Update/10                                                    1.35 us         1.32 us       497778 items_per_second=7.58519M/s
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Update/20                                                    2.55 us         2.57 us       280000 items_per_second=7.7913M/s
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Update/50                                                    5.96 us         6.00 us       112000 items_per_second=8.33488M/s
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Update/100                                                   11.5 us         11.4 us        56000 items_per_second=8.74146M/s
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Update/1000                                                   132 us          132 us         4978 items_per_second=7.58552M/s
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::Update/10000                                                 1908 us         1927 us          373 items_per_second=5.18957M/s
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::PickSearch/100                                                153 ns          153 ns      4480000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::PickSearch/1000                                               179 ns          176 ns      3733333
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::PickSearch/10000                                              647 ns          645 ns       896000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::PickSearch/100000                                            7272 ns         7324 ns        89600
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::RangeSearch/100                                              97.1 ns         95.2 ns      6400000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::RangeSearch/1000                                              126 ns          126 ns      5600000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::RangeSearch/10000                                             704 ns          698 ns       896000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::RangeSearch/100000                                           7449 ns         7499 ns        89600
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::FrustumCulling/1000                                         0.326 us        0.330 us      2133333
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::FrustumCulling/10000                                         1.80 us         1.80 us       373333
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::CollisionDetection<SeqExec>/100                              3.83 us         3.85 us       186667
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::CollisionDetection<SeqExec>/1000                             76.7 us         76.7 us         8960
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::CollisionDetection<SeqExec>/10000                            3927 us         3928 us          179
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::CollisionDetection<SeqExec>/100000                         103403 us       101562 us            6
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::CollisionDetection<ParExec>/100                              4.23 us         4.24 us       165926
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::CollisionDetection<ParExec>/1000                             77.9 us         78.5 us         8960
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::CollisionDetection<ParExec>/10000                            1187 us          942 us          896
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::CollisionDetection<ParExec>/100000                          36582 us        21875 us           30
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::CollisionDetection__WithOtherTree/100                        5.61 us         5.62 us       100000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::CollisionDetection__WithOtherTree/1000                       51.0 us         50.2 us        11200
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::CollisionDetection__WithOtherTree/10000                      1289 us         1311 us          560
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::CollisionDetection__WithOtherTree/100000                    35447 us        35156 us           20
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::RayIntersectedFirst/100                                      1.35 us         1.35 us       497778
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::RayIntersectedFirst/1000                                     2.03 us         2.04 us       344615
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::RayIntersectedFirst/10000                                    6.14 us         6.14 us       112000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::RayIntersectedFirst/100000                                   58.8 us         59.4 us        10000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::RayIntersectedAll/100                                       0.371 us        0.369 us      1947826
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::RayIntersectedAll/1000                                      0.989 us        0.984 us       746667
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::RayIntersectedAll/10000                                      5.55 us         5.62 us       100000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithoutReverseMap::RayIntersectedAll/100000                                     70.3 us         71.1 us        11200
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create<3, SeqExec>/10                                         0.823 us        0.837 us       896000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create<3, SeqExec>/20                                          1.42 us         1.41 us       497778
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create<3, SeqExec>/50                                          2.41 us         2.41 us       298667
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create<3, SeqExec>/100                                         5.49 us         5.44 us       112000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create<3, SeqExec>/1000                                        50.4 us         50.2 us        11200
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create<3, SeqExec>/10000                                        720 us          732 us          896
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create<3, SeqExec>/100000                                      8525 us         8507 us           90
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create<3, SeqExec>/1000000                                   159603 us       160156 us            4
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create<3, ParExec>/10                                          1.57 us         1.54 us       497778
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create<3, ParExec>/20                                          3.16 us         3.05 us       235789
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create<3, ParExec>/50                                          11.8 us         8.30 us        64000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create<3, ParExec>/100                                         17.1 us         16.5 us        40727
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create<3, ParExec>/1000                                        81.9 us         78.5 us         8960
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create<3, ParExec>/10000                                        534 us          547 us         1000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create<3, ParExec>/100000                                      5110 us         5162 us          112
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create<3, ParExec>/1000000                                   125172 us       122396 us            6
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/10                    0.832 us        0.816 us       746667
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/20                     1.41 us         1.40 us       448000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/50                     3.08 us         3.07 us       224000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/100                    7.37 us         7.32 us        89600
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/1000                   57.0 us         57.8 us        10000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/10000                   775 us          785 us          896
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/100000                 9436 us         9583 us           75
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/1000000              165226 us       167969 us            4
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/10                     1.59 us         1.53 us       448000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/20                     3.13 us         2.96 us       263529
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/50                     9.38 us         8.30 us        64000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/100                    16.8 us         16.9 us        40727
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/1000                   84.8 us         85.4 us         8960
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/10000                   522 us          516 us         1120
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/100000                 4925 us         4849 us          145
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/1000000              109040 us       109375 us            6
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Insert__Bulk<3, SeqExec>/10                                    2.09 us         2.10 us       320000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Insert__Bulk<3, SeqExec>/20                                    1.85 us         1.80 us       373333
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Insert__Bulk<3, SeqExec>/50                                    3.28 us         3.15 us       213333
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Insert__Bulk<3, SeqExec>/100                                   5.18 us         4.88 us       112000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Insert__Bulk<3, SeqExec>/1000                                  49.6 us         50.0 us        10000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Insert__Bulk<3, SeqExec>/10000                                  788 us          750 us          896
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Insert__Bulk<3, SeqExec>/100000                               10736 us        10498 us           64
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Insert__Bulk<3, SeqExec>/1000000                             147484 us       146875 us            5
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Insert__Bulk<3, ParExec>/10                                    2.36 us         2.29 us       320000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Insert__Bulk<3, ParExec>/20                                    3.56 us         3.38 us       203636
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Insert__Bulk<3, ParExec>/50                                    7.85 us         7.32 us        74667
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Insert__Bulk<3, ParExec>/100                                   13.2 us         12.3 us        56000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Insert__Bulk<3, ParExec>/1000                                  75.5 us         71.1 us        11200
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Insert__Bulk<3, ParExec>/10000                                  725 us          715 us          896
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Insert__Bulk<3, ParExec>/100000                                8770 us         8681 us           90
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Insert__Bulk<3, ParExec>/1000000                             125231 us       125000 us            6
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::InsertToLeaf/10                                               0.278 us        0.276 us      2488889
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::InsertToLeaf/20                                               0.277 us        0.276 us      2488889
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::InsertToLeaf/50                                               0.277 us        0.276 us      2488889
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::InsertToLeaf/100                                              0.279 us        0.276 us      2488889
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::InsertToLeaf/1000                                             0.277 us        0.276 us      2488889
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::InsertToLeaf/10000                                            0.276 us        0.276 us      2488889
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Insert__RebalanceMode/10                                       1.33 us         1.34 us       560000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Insert__RebalanceMode/20                                       3.23 us         3.22 us       213333
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Insert__RebalanceMode/50                                       5.62 us         5.58 us       112000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Insert__RebalanceMode/100                                      12.4 us         12.3 us        56000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Insert__RebalanceMode/1000                                      137 us          137 us         5600
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Insert__RebalanceMode/10000                                    1670 us         1689 us          407
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Update/10                                                      1.26 us         1.26 us       560000 items_per_second=7.96444M/s
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Update/20                                                      2.34 us         2.29 us       280000 items_per_second=8.74146M/s
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Update/50                                                      5.57 us         5.44 us       112000 items_per_second=9.18974M/s
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Update/100                                                     11.0 us         11.0 us        64000 items_per_second=9.10222M/s
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Update/1000                                                     132 us          134 us         5600 items_per_second=7.46667M/s
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::Update/10000                                                   1840 us         1812 us          345 items_per_second=5.52M/s
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::PickSearch/100                                                  147 ns          146 ns      4480000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::PickSearch/1000                                                 157 ns          157 ns      4480000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::PickSearch/10000                                                210 ns          213 ns      3446154
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::PickSearch/100000                                               316 ns          321 ns      2240000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::RangeSearch/100                                                98.9 ns          100 ns      7466667
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::RangeSearch/1000                                                102 ns          103 ns      6400000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::RangeSearch/10000                                               147 ns          148 ns      4977778
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::RangeSearch/100000                                              389 ns          392 ns      1792000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::FrustumCulling/1000                                           0.274 us        0.279 us      2635294
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::FrustumCulling/10000                                          0.403 us        0.408 us      1723077
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::CollisionDetection<SeqExec>/100                                3.79 us         3.75 us       179200
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::CollisionDetection<SeqExec>/1000                               66.3 us         67.0 us        11200
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::CollisionDetection<SeqExec>/10000                              3440 us         3370 us          204
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::CollisionDetection<SeqExec>/100000                            94989 us        95982 us            7
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::CollisionDetection<ParExec>/100                                4.18 us         4.14 us       165926
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::CollisionDetection<ParExec>/1000                               67.0 us         67.0 us        11200
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::CollisionDetection<ParExec>/10000                               873 us          607 us         1339
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::CollisionDetection<ParExec>/100000                            32897 us        22866 us           41
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::CollisionDetection__WithOtherTree/100                          5.21 us         5.16 us       112000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::CollisionDetection__WithOtherTree/1000                         35.3 us         35.3 us        20364
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::CollisionDetection__WithOtherTree/10000                         827 us          816 us          747
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::CollisionDetection__WithOtherTree/100000                      23977 us        23958 us           30
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::RayIntersectedFirst/100                                       0.293 us        0.292 us      2357895
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::RayIntersectedFirst/1000                                      0.342 us        0.338 us      2036364
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::RayIntersectedFirst/10000                                     0.627 us        0.628 us      1120000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::RayIntersectedFirst/100000                                     1.30 us         1.31 us       560000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::RayIntersectedAll/100                                         0.283 us        0.283 us      2488889
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::RayIntersectedAll/1000                                        0.335 us        0.337 us      2133333
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::RayIntersectedAll/10000                                       0.630 us        0.628 us      1120000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithoutReverseMap::RayIntersectedAll/100000                                       2.37 us         2.34 us       280000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Create<3, SeqExec>/10                                     0.910 us        0.900 us       746667
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Create<3, SeqExec>/20                                      1.48 us         1.48 us       497778
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Create<3, SeqExec>/50                                      2.48 us         2.51 us       298667
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Create<3, SeqExec>/100                                     4.92 us         5.00 us       100000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Create<3, SeqExec>/1000                                    39.6 us         39.2 us        17920
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Create<3, SeqExec>/10000                                    578 us          572 us         1120
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Create<3, SeqExec>/100000                                  6108 us         6138 us          112
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Create<3, SeqExec>/1000000                                78694 us        79861 us            9
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Create<3, ParExec>/10                                      1.65 us         1.61 us       407273
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Create<3, ParExec>/20                                      3.12 us         2.98 us       235789
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Create<3, ParExec>/50                                      10.2 us         9.07 us        89600
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Create<3, ParExec>/100                                     21.7 us         18.0 us        40727
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Create<3, ParExec>/1000                                    74.8 us         66.3 us         8960
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Create<3, ParExec>/10000                                    391 us          385 us         1867
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Create<3, ParExec>/100000                                  2874 us         2761 us          249
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Create<3, ParExec>/1000000                                40374 us        40799 us           18
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/10                0.908 us        0.907 us       896000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/20                 1.47 us         1.48 us       497778
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/50                 3.04 us         3.07 us       224000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/100                6.71 us         6.63 us        89600
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/1000               49.1 us         48.7 us        14452
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/10000               656 us          656 us         1120
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/100000             6911 us         6836 us          112
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/1000000           86635 us        84821 us            7
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/10                 1.76 us         1.65 us       407273
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/20                 3.15 us         2.65 us       235789
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/50                 10.4 us         9.21 us        74667
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/100                20.5 us         19.2 us        40727
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/1000               76.7 us         75.0 us         8960
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/10000               398 us          354 us         1723
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/100000             2868 us         2887 us          249
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/1000000           39223 us        39474 us           19
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Insert__Bulk<3, SeqExec>/10                               0.997 us         1.00 us       746667
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Insert__Bulk<3, SeqExec>/20                                1.52 us         1.54 us       497778
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Insert__Bulk<3, SeqExec>/50                                2.91 us         2.95 us       248889
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Insert__Bulk<3, SeqExec>/100                               4.87 us         4.97 us       144516
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Insert__Bulk<3, SeqExec>/1000                              50.7 us         51.6 us        10000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Insert__Bulk<3, SeqExec>/10000                              624 us          628 us         1120
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Insert__Bulk<3, SeqExec>/100000                            7103 us         7115 us          112
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Insert__Bulk<3, SeqExec>/1000000                          80796 us        80357 us            7
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Insert__Bulk<3, ParExec>/10                                1.63 us         1.57 us       407273
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Insert__Bulk<3, ParExec>/20                                2.70 us         2.51 us       298667
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Insert__Bulk<3, ParExec>/50                                7.58 us         7.15 us        89600
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Insert__Bulk<3, ParExec>/100                               9.81 us         9.21 us        74667
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Insert__Bulk<3, ParExec>/1000                              56.7 us         56.2 us        10000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Insert__Bulk<3, ParExec>/10000                              498 us          488 us         1120
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Insert__Bulk<3, ParExec>/100000                            5149 us         5156 us          100
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Insert__Bulk<3, ParExec>/1000000                          61490 us        62500 us           11
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::InsertToLeaf/10                                           0.321 us        0.322 us      2133333
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::InsertToLeaf/20                                           0.321 us        0.315 us      2133333
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::InsertToLeaf/50                                           0.322 us        0.328 us      2240000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::InsertToLeaf/100                                          0.322 us        0.321 us      2240000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::InsertToLeaf/1000                                         0.324 us        0.321 us      2240000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::InsertToLeaf/10000                                        0.324 us        0.328 us      2240000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Insert__RebalanceMode/10                                   1.61 us         1.60 us       448000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Insert__RebalanceMode/20                                   3.52 us         3.53 us       203636
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Insert__RebalanceMode/50                                   5.84 us         5.94 us       100000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Insert__RebalanceMode/100                                  11.5 us         11.4 us        56000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Insert__RebalanceMode/1000                                 96.2 us         96.3 us         7467
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Insert__RebalanceMode/10000                                1190 us         1172 us          560
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Update/10                                                 0.924 us        0.921 us       746667 items_per_second=10.8606M/s
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Update/20                                                  1.64 us         1.61 us       407273 items_per_second=12.4121M/s
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Update/50                                                  3.80 us         3.75 us       179200 items_per_second=13.3358M/s
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Update/100                                                 7.48 us         7.50 us        89600 items_per_second=13.3358M/s
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Update/1000                                                87.8 us         87.2 us         8960 items_per_second=11.4688M/s
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::Update/10000                                               1514 us         1535 us          448 items_per_second=6.51636M/s
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::PickSearch/100                                              158 ns          157 ns      4480000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::PickSearch/1000                                             191 ns          193 ns      3733333
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::PickSearch/10000                                            715 ns          711 ns      1120000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::PickSearch/100000                                          7287 ns         7394 ns       112000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::RangeSearch/100                                            98.8 ns         97.7 ns      6400000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::RangeSearch/1000                                            130 ns          132 ns      6400000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::RangeSearch/10000                                           727 ns          725 ns      1120000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::RangeSearch/100000                                         7882 ns         7847 ns        89600
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::FrustumCulling/1000                                       0.238 us        0.241 us      2986667
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::FrustumCulling/10000                                       1.62 us         1.60 us       448000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::CollisionDetection<SeqExec>/100                            3.76 us         3.77 us       186667
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::CollisionDetection<SeqExec>/1000                           76.0 us         75.0 us         8960
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::CollisionDetection<SeqExec>/10000                          3924 us         3841 us          179
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::CollisionDetection<SeqExec>/100000                       102751 us       104167 us            6
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::CollisionDetection<ParExec>/100                            4.28 us         4.24 us       165926
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::CollisionDetection<ParExec>/1000                           77.8 us         78.5 us         8960
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::CollisionDetection<ParExec>/10000                          1194 us         1004 us          747
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::CollisionDetection<ParExec>/100000                        38535 us        19832 us           26
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::CollisionDetection__WithOtherTree/100                      11.0 us         11.0 us        64000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::CollisionDetection__WithOtherTree/1000                     95.6 us         96.3 us         7467
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::CollisionDetection__WithOtherTree/10000                    1902 us         1927 us          373
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::CollisionDetection__WithOtherTree/100000                  44976 us        44922 us           16
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::RayIntersectedFirst/100                                   0.526 us        0.531 us      1000000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::RayIntersectedFirst/1000                                   1.27 us         1.28 us       560000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::RayIntersectedFirst/10000                                  5.68 us         5.78 us       100000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::RayIntersectedFirst/100000                                 60.6 us         60.0 us        11200
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::RayIntersectedAll/100                                     0.462 us        0.460 us      1493333
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::RayIntersectedAll/1000                                     1.19 us         1.17 us       560000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::RayIntersectedAll/10000                                    6.28 us         6.28 us       112000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Regular_WithReverseMap::RayIntersectedAll/100000                                   75.5 us         76.7 us         8960
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Create<3, SeqExec>/10                                       0.932 us        0.942 us       746667
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Create<3, SeqExec>/20                                        1.42 us         1.44 us       497778
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Create<3, SeqExec>/50                                        2.30 us         2.30 us       298667
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Create<3, SeqExec>/100                                       5.11 us         5.16 us       100000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Create<3, SeqExec>/1000                                      45.0 us         45.5 us        15448
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Create<3, SeqExec>/10000                                      657 us          656 us         1120
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Create<3, SeqExec>/100000                                    8217 us         8160 us           90
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Create<3, SeqExec>/1000000                                 111341 us       111979 us            6
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Create<3, ParExec>/10                                        1.82 us         1.81 us       448000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Create<3, ParExec>/20                                        3.14 us         3.05 us       235789
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Create<3, ParExec>/50                                        11.1 us         10.3 us        89600
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Create<3, ParExec>/100                                       17.9 us         15.7 us        44800
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Create<3, ParExec>/1000                                      77.0 us         73.9 us        11200
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Create<3, ParExec>/10000                                      455 us          455 us         1545
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Create<3, ParExec>/100000                                    4284 us         4270 us          172
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Create<3, ParExec>/1000000                                  70115 us        69602 us           11
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/10                  0.903 us        0.900 us       746667
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/20                   1.41 us         1.41 us       497778
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/50                   2.85 us         2.85 us       235789
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/100                  6.79 us         6.84 us       112000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/1000                 53.5 us         53.0 us        11200
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/10000                 717 us          715 us          896
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/100000               8413 us         8333 us           90
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/1000000            119011 us       117188 us            6
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Create__OversizedModelspace<3, ParExec>/10                   1.63 us         1.53 us       448000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Create__OversizedModelspace<3, ParExec>/20                   3.22 us         2.51 us       224000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Create__OversizedModelspace<3, ParExec>/50                   7.72 us         7.32 us        89600
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Create__OversizedModelspace<3, ParExec>/100                  16.1 us         15.7 us        40727
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Create__OversizedModelspace<3, ParExec>/1000                 82.5 us         78.1 us        11200
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Create__OversizedModelspace<3, ParExec>/10000                 504 us          488 us         1120
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Create__OversizedModelspace<3, ParExec>/100000               4876 us         4883 us          112
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Create__OversizedModelspace<3, ParExec>/1000000             77087 us        76705 us           11
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Insert__Bulk<3, SeqExec>/10                                  1.01 us         1.00 us       640000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Insert__Bulk<3, SeqExec>/20                                  1.54 us         1.53 us       448000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Insert__Bulk<3, SeqExec>/50                                  2.73 us         2.73 us       263529
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Insert__Bulk<3, SeqExec>/100                                 5.00 us         4.75 us       154483
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Insert__Bulk<3, SeqExec>/1000                                44.2 us         44.3 us        14452
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Insert__Bulk<3, SeqExec>/10000                                626 us          628 us         1120
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Insert__Bulk<3, SeqExec>/100000                              8175 us         8160 us           90
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Insert__Bulk<3, SeqExec>/1000000                           104809 us       104911 us            7
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Insert__Bulk<3, ParExec>/10                                  1.53 us         1.50 us       448000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Insert__Bulk<3, ParExec>/20                                  2.61 us         2.29 us       280000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Insert__Bulk<3, ParExec>/50                                  6.15 us         5.62 us       100000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Insert__Bulk<3, ParExec>/100                                 9.64 us         8.12 us       100000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Insert__Bulk<3, ParExec>/1000                                59.8 us         60.0 us        11200
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Insert__Bulk<3, ParExec>/10000                                563 us          558 us         1120
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Insert__Bulk<3, ParExec>/100000                              6462 us         6417 us          112
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Insert__Bulk<3, ParExec>/1000000                            76814 us        75893 us            7
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::InsertToLeaf/10                                             0.328 us        0.330 us      2133333
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::InsertToLeaf/20                                             0.329 us        0.315 us      2133333
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::InsertToLeaf/50                                             0.326 us        0.322 us      2133333
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::InsertToLeaf/100                                            0.329 us        0.328 us      2240000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::InsertToLeaf/1000                                           0.328 us        0.330 us      2133333
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::InsertToLeaf/10000                                          0.333 us        0.335 us      1866667
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Insert__RebalanceMode/10                                     1.63 us         1.61 us       407273
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Insert__RebalanceMode/20                                     3.45 us         3.45 us       203636
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Insert__RebalanceMode/50                                     5.72 us         5.72 us       112000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Insert__RebalanceMode/100                                    12.5 us         12.5 us        64000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Insert__RebalanceMode/1000                                    113 us          115 us         6400
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Insert__RebalanceMode/10000                                  1451 us         1443 us          498
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Update/10                                                   0.914 us        0.921 us       746667 items_per_second=10.8606M/s
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Update/20                                                    1.65 us         1.65 us       407273 items_per_second=12.1235M/s
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Update/50                                                    3.66 us         3.60 us       186667 items_per_second=13.8915M/s
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Update/100                                                   7.45 us         7.32 us        89600 items_per_second=13.6533M/s
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Update/1000                                                  92.3 us         92.1 us         7467 items_per_second=10.8611M/s
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::Update/10000                                                 1392 us         1412 us          498 items_per_second=7.08267M/s
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::PickSearch/100                                                185 ns          184 ns      3733333
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::PickSearch/1000                                               219 ns          215 ns      3200000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::PickSearch/10000                                              392 ns          384 ns      1792000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::PickSearch/100000                                             756 ns          732 ns       896000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::RangeSearch/100                                               131 ns          128 ns      5600000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::RangeSearch/1000                                              190 ns          193 ns      3733333
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::RangeSearch/10000                                             740 ns          732 ns       896000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::RangeSearch/100000                                           7665 ns         7499 ns        89600
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::FrustumCulling/1000                                         0.191 us        0.193 us      3733333
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::FrustumCulling/10000                                        0.222 us        0.220 us      3200000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::CollisionDetection<SeqExec>/100                              3.75 us         3.77 us       186667
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::CollisionDetection<SeqExec>/1000                             66.2 us         65.6 us        11200
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::CollisionDetection<SeqExec>/10000                            3416 us         3370 us          204
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::CollisionDetection<SeqExec>/100000                          99505 us        98214 us            7
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::CollisionDetection<ParExec>/100                              4.22 us         4.24 us       165926
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::CollisionDetection<ParExec>/1000                             67.5 us         67.0 us        11200
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::CollisionDetection<ParExec>/10000                             881 us          753 us          747
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::CollisionDetection<ParExec>/100000                          35265 us        26228 us           28
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::CollisionDetection__WithOtherTree/100                        15.5 us         15.7 us        44800
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::CollisionDetection__WithOtherTree/1000                        106 us          107 us         7467
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::CollisionDetection__WithOtherTree/10000                      3268 us         3301 us          213
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::CollisionDetection__WithOtherTree/100000                    61381 us        62500 us           11
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::RayIntersectedFirst/100                                     0.671 us        0.663 us       896000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::RayIntersectedFirst/1000                                    0.930 us        0.921 us       746667
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::RayIntersectedFirst/10000                                    2.52 us         2.51 us       280000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::RayIntersectedFirst/100000                                   6.17 us         6.14 us       112000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::RayIntersectedAll/100                                       0.517 us        0.516 us      1120000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::RayIntersectedAll/1000                                      0.736 us        0.732 us       896000
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::RayIntersectedAll/10000                                      1.89 us         1.88 us       373333
Benchmarks::DynamicOrthoTreeBox__MinPoint_Loose_WithReverseMap::RayIntersectedAll/100000                                     7.99 us         8.02 us        89600
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Create<3, SeqExec>/10                                          0.879 us        0.889 us       896000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Create<3, SeqExec>/20                                           1.54 us         1.53 us       448000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Create<3, SeqExec>/50                                           2.65 us         2.67 us       263529
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Create<3, SeqExec>/100                                          5.41 us         5.47 us       100000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Create<3, SeqExec>/1000                                         45.2 us         44.5 us        15448
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Create<3, SeqExec>/10000                                         665 us          663 us          896
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Create<3, SeqExec>/100000                                       7060 us         6975 us          112
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Create<3, SeqExec>/1000000                                    120059 us       122396 us            6
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Create<3, ParExec>/10                                           1.73 us         1.61 us       407273
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Create<3, ParExec>/20                                           3.32 us         2.72 us       224000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Create<3, ParExec>/50                                           12.7 us         11.2 us        64000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Create<3, ParExec>/100                                          20.8 us         18.4 us        40727
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Create<3, ParExec>/1000                                         79.7 us         71.5 us         8960
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Create<3, ParExec>/10000                                         461 us          440 us         1493
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Create<3, ParExec>/100000                                       3696 us         3676 us          187
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Create<3, ParExec>/1000000                                     76891 us        75284 us           11
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/10                     0.882 us        0.879 us       746667
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/20                      1.54 us         1.53 us       448000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/50                      3.34 us         3.37 us       213333
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/100                     7.58 us         7.50 us        89600
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/1000                    53.5 us         54.7 us        10000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/10000                    727 us          732 us          896
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/100000                  7683 us         7673 us          112
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/1000000               128904 us       127604 us            6
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/10                      1.74 us         1.69 us       407273
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/20                      3.08 us         2.86 us       224000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/50                      7.94 us         7.32 us        89600
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/100                     26.4 us         23.4 us        44800
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/1000                    82.2 us         76.7 us         8960
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/10000                    449 us          444 us         1723
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/100000                  3621 us         3606 us          195
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Create__OversizedModelspace<3, ParExec>/1000000                76820 us        78125 us            9
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Insert__Bulk<3, SeqExec>/10                                     1.07 us         1.07 us       746667
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Insert__Bulk<3, SeqExec>/20                                     1.71 us         1.71 us       448000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Insert__Bulk<3, SeqExec>/50                                     3.34 us         3.30 us       203636
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Insert__Bulk<3, SeqExec>/100                                    5.71 us         5.62 us       100000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Insert__Bulk<3, SeqExec>/1000                                   58.7 us         58.6 us        11200
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Insert__Bulk<3, SeqExec>/10000                                   780 us          785 us          896
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Insert__Bulk<3, SeqExec>/100000                                 9640 us         9583 us           75
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Insert__Bulk<3, SeqExec>/1000000                              133359 us       134375 us            5
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Insert__Bulk<3, ParExec>/10                                     1.98 us         1.88 us       407273
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Insert__Bulk<3, ParExec>/20                                     3.37 us         3.37 us       194783
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Insert__Bulk<3, ParExec>/50                                     7.69 us         6.98 us        89600
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Insert__Bulk<3, ParExec>/100                                    12.6 us         10.6 us        56000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Insert__Bulk<3, ParExec>/1000                                   71.1 us         69.8 us         8960
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Insert__Bulk<3, ParExec>/10000                                   672 us          670 us         1120
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Insert__Bulk<3, ParExec>/100000                                 8329 us         8333 us           90
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Insert__Bulk<3, ParExec>/1000000                              111340 us       104167 us            6
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::InsertToLeaf/10                                                0.280 us        0.285 us      2635294
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::InsertToLeaf/20                                                0.280 us        0.276 us      2488889
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::InsertToLeaf/50                                                0.280 us        0.283 us      2488889
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::InsertToLeaf/100                                               0.282 us        0.283 us      2488889
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::InsertToLeaf/1000                                              0.283 us        0.283 us      2488889
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::InsertToLeaf/10000                                             0.283 us        0.283 us      2488889
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Insert__RebalanceMode/10                                        1.62 us         1.64 us       448000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Insert__RebalanceMode/20                                        3.81 us         3.77 us       186667
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Insert__RebalanceMode/50                                        6.48 us         6.42 us       112000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Insert__RebalanceMode/100                                       12.8 us         12.6 us        49778
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Insert__RebalanceMode/1000                                       113 us          112 us         5600
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Insert__RebalanceMode/10000                                     1374 us         1381 us          498
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Update/10                                                      0.965 us        0.963 us       746667 items_per_second=10.3884M/s
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Update/20                                                       1.69 us         1.69 us       407273 items_per_second=11.8479M/s
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Update/50                                                       4.01 us         3.99 us       172308 items_per_second=12.5315M/s
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Update/100                                                      7.70 us         7.67 us        89600 items_per_second=13.0327M/s
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Update/1000                                                     94.3 us         94.2 us         7467 items_per_second=10.6197M/s
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::Update/10000                                                    1567 us         1574 us          407 items_per_second=6.35317M/s
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::PickSearch/100                                                   141 ns          141 ns      4977778
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::PickSearch/1000                                                  167 ns          165 ns      4072727
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::PickSearch/10000                                                 630 ns          628 ns      1120000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::PickSearch/100000                                               7132 ns         7115 ns       112000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::RangeSearch/100                                                 91.8 ns         92.1 ns      7466667
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::RangeSearch/1000                                                 117 ns          117 ns      6400000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::RangeSearch/10000                                                693 ns          698 ns       896000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::RangeSearch/100000                                              7870 ns         7952 ns        74667
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::FrustumCulling/1000                                            0.208 us        0.205 us      3200000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::FrustumCulling/10000                                            1.61 us         1.64 us       448000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::CollisionDetection<SeqExec>/100                                 3.76 us         3.75 us       179200
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::CollisionDetection<SeqExec>/1000                                77.2 us         76.7 us         8960
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::CollisionDetection<SeqExec>/10000                               3903 us         3928 us          179
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::CollisionDetection<SeqExec>/100000                            106463 us       104911 us            7
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::CollisionDetection<ParExec>/100                                 4.30 us         4.33 us       165926
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::CollisionDetection<ParExec>/1000                                77.8 us         78.1 us        11200
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::CollisionDetection<ParExec>/10000                               1186 us          921 us          560
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::CollisionDetection<ParExec>/100000                             38686 us        22978 us           34
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::CollisionDetection__WithOtherTree/100                           5.49 us         5.62 us       100000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::CollisionDetection__WithOtherTree/1000                          51.3 us         51.6 us        10000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::CollisionDetection__WithOtherTree/10000                         1270 us         1283 us          560
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::CollisionDetection__WithOtherTree/100000                       36482 us        37007 us           19
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::RayIntersectedFirst/100                                        0.349 us        0.345 us      1947826
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::RayIntersectedFirst/1000                                       0.916 us        0.879 us       746667
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::RayIntersectedFirst/10000                                       4.90 us         5.00 us       100000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::RayIntersectedFirst/100000                                      57.7 us         57.8 us        10000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::RayIntersectedAll/100                                          0.353 us        0.353 us      2036364
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::RayIntersectedAll/1000                                         0.971 us        0.984 us       746667
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::RayIntersectedAll/10000                                         5.48 us         5.47 us       100000
Benchmarks::DynamicOrthoTreeBox__MBR_Regular_WithReverseMap::RayIntersectedAll/100000                                        72.0 us         71.5 us         8960
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Create<3, SeqExec>/10                                            0.836 us        0.837 us       896000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Create<3, SeqExec>/20                                             1.44 us         1.44 us       497778
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Create<3, SeqExec>/50                                             2.39 us         2.41 us       298667
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Create<3, SeqExec>/100                                            5.42 us         5.44 us       112000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Create<3, SeqExec>/1000                                           48.4 us         48.7 us        14452
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Create<3, SeqExec>/10000                                           752 us          739 us         1120
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Create<3, SeqExec>/100000                                         9129 us         9167 us           75
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Create<3, SeqExec>/1000000                                      170817 us       171875 us            4
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Create<3, ParExec>/10                                             1.62 us         1.53 us       407273
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Create<3, ParExec>/20                                             2.99 us         2.72 us       235789
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Create<3, ParExec>/50                                             10.5 us         8.16 us        74667
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Create<3, ParExec>/100                                            17.9 us         17.1 us        44800
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Create<3, ParExec>/1000                                           81.1 us         76.7 us         8960
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Create<3, ParExec>/10000                                           543 us          516 us         1000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Create<3, ParExec>/100000                                         5545 us         5580 us          112
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Create<3, ParExec>/1000000                                      118166 us       119792 us            6
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/10                       0.831 us        0.816 us       746667
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/20                        1.41 us         1.40 us       448000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/50                        3.00 us         3.05 us       235789
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/100                       7.38 us         7.32 us        89600
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/1000                      56.4 us         56.2 us        10000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/10000                      805 us          820 us          896
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/100000                   10089 us         9896 us           90
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Create__OversizedModelspace<3, SeqExec>/1000000                 176829 us       175781 us            4
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Create__OversizedModelspace<3, ParExec>/10                        1.65 us         1.60 us       448000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Create__OversizedModelspace<3, ParExec>/20                        2.91 us         2.79 us       224000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Create__OversizedModelspace<3, ParExec>/50                        10.0 us         8.37 us        74667
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Create__OversizedModelspace<3, ParExec>/100                       15.6 us         15.3 us        44800
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Create__OversizedModelspace<3, ParExec>/1000                      86.7 us         79.5 us         7467
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Create__OversizedModelspace<3, ParExec>/10000                      550 us          547 us         1000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Create__OversizedModelspace<3, ParExec>/100000                    5471 us         5441 us          112
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Create__OversizedModelspace<3, ParExec>/1000000                 121436 us       122396 us            6
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Insert__Bulk<3, SeqExec>/10                                       1.05 us         1.05 us       640000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Insert__Bulk<3, SeqExec>/20                                       1.64 us         1.64 us       448000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Insert__Bulk<3, SeqExec>/50                                       3.01 us         3.00 us       224000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Insert__Bulk<3, SeqExec>/100                                      5.03 us         5.16 us       100000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Insert__Bulk<3, SeqExec>/1000                                     50.6 us         51.6 us        10000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Insert__Bulk<3, SeqExec>/10000                                     805 us          795 us          747
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Insert__Bulk<3, SeqExec>/100000                                  10512 us        10498 us           64
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Insert__Bulk<3, SeqExec>/1000000                                151781 us       152344 us            4
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Insert__Bulk<3, ParExec>/10                                       1.92 us         1.84 us       373333
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Insert__Bulk<3, ParExec>/20                                       3.12 us         2.93 us       213333
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Insert__Bulk<3, ParExec>/50                                       7.14 us         6.88 us       100000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Insert__Bulk<3, ParExec>/100                                      12.3 us         11.5 us        74667
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Insert__Bulk<3, ParExec>/1000                                     72.1 us         69.8 us        11200
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Insert__Bulk<3, ParExec>/10000                                     751 us          750 us          896
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Insert__Bulk<3, ParExec>/100000                                   9598 us         9583 us           75
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Insert__Bulk<3, ParExec>/1000000                                140389 us       140625 us            4
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::InsertToLeaf/10                                                  0.283 us        0.283 us      2488889
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::InsertToLeaf/20                                                  0.284 us        0.283 us      2488889
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::InsertToLeaf/50                                                  0.283 us        0.278 us      2357895
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::InsertToLeaf/100                                                 0.326 us        0.308 us      2488889
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::InsertToLeaf/1000                                                0.282 us        0.279 us      2240000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::InsertToLeaf/10000                                               0.282 us        0.283 us      2488889
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Insert__RebalanceMode/10                                          1.59 us         1.60 us       448000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Insert__RebalanceMode/20                                          3.67 us         3.68 us       186667
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Insert__RebalanceMode/50                                          6.15 us         6.14 us       112000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Insert__RebalanceMode/100                                         13.3 us         13.2 us        49778
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Insert__RebalanceMode/1000                                         141 us          141 us         4978
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Insert__RebalanceMode/10000                                       1786 us         1766 us          407
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Update/10                                                        0.950 us        0.963 us       746667 items_per_second=10.3884M/s
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Update/20                                                         1.64 us         1.61 us       407273 items_per_second=12.4121M/s
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Update/50                                                         3.90 us         3.84 us       179200 items_per_second=13.0327M/s
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Update/100                                                        7.57 us         7.32 us        89600 items_per_second=13.6533M/s
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Update/1000                                                       93.6 us         94.2 us         7467 items_per_second=10.6197M/s
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::Update/10000                                                      1533 us         1537 us          498 items_per_second=6.50449M/s
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::PickSearch/100                                                     142 ns          138 ns      4977778
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::PickSearch/1000                                                    166 ns          160 ns      4480000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::PickSearch/10000                                                   241 ns          220 ns      3200000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::PickSearch/100000                                                  320 ns          315 ns      2133333
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::RangeSearch/100                                                   94.7 ns         95.9 ns      8960000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::RangeSearch/1000                                                  94.1 ns         92.8 ns      6400000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::RangeSearch/10000                                                  143 ns          143 ns      4480000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::RangeSearch/100000                                                 387 ns          392 ns      1792000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::FrustumCulling/1000                                              0.159 us        0.159 us      3733333
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::FrustumCulling/10000                                             0.219 us        0.220 us      3200000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::CollisionDetection<SeqExec>/100                                   3.75 us         3.75 us       179200
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::CollisionDetection<SeqExec>/1000                                  71.5 us         68.0 us         8960
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::CollisionDetection<SeqExec>/10000                                 3453 us         3446 us          195
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::CollisionDetection<SeqExec>/100000                               95422 us        96354 us            6
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::CollisionDetection<ParExec>/100                                   4.24 us         4.24 us       165926
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::CollisionDetection<ParExec>/1000                                  67.7 us         68.0 us         8960
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::CollisionDetection<ParExec>/10000                                  880 us          600 us         1120
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::CollisionDetection<ParExec>/100000                               32033 us        22804 us           37
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::CollisionDetection__WithOtherTree/100                             5.20 us         5.31 us       100000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::CollisionDetection__WithOtherTree/1000                            35.0 us         35.3 us        20364
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::CollisionDetection__WithOtherTree/10000                            826 us          837 us          896
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::CollisionDetection__WithOtherTree/100000                         33701 us        33854 us           24
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::RayIntersectedFirst/100                                          0.283 us        0.283 us      2488889
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::RayIntersectedFirst/1000                                         0.338 us        0.338 us      2036364
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::RayIntersectedFirst/10000                                        0.615 us        0.614 us      1120000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::RayIntersectedFirst/100000                                        1.31 us         1.32 us       497778
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::RayIntersectedAll/100                                            0.286 us        0.289 us      2488889
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::RayIntersectedAll/1000                                           0.332 us        0.330 us      2036364
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::RayIntersectedAll/10000                                          0.634 us        0.628 us      1120000
Benchmarks::DynamicOrthoTreeBox__MBR_Loose_WithReverseMap::RayIntersectedAll/100000                                          2.35 us         2.35 us       298667
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create<3, SeqExec>/10                                   0.684 us        0.684 us      1120000
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create<3, SeqExec>/20                                    1.31 us         1.31 us       560000
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create<3, SeqExec>/50                                    2.25 us         2.25 us       320000
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create<3, SeqExec>/100                                   4.29 us         4.30 us       160000
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create<3, SeqExec>/1000                                  35.7 us         35.3 us        19478
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create<3, SeqExec>/10000                                  537 us          547 us         1000
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create<3, SeqExec>/100000                                5693 us         5580 us          112
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create<3, SeqExec>/1000000                              62817 us        62500 us            9
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create<3, ParExec>/10                                    1.54 us         1.44 us       497778
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create<3, ParExec>/20                                    2.76 us         2.57 us       280000
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create<3, ParExec>/50                                    9.37 us         8.37 us       112000
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create<3, ParExec>/100                                   17.8 us         15.4 us        49778
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create<3, ParExec>/1000                                  71.2 us         62.8 us        11200
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create<3, ParExec>/10000                                  353 us          293 us         2133
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create<3, ParExec>/100000                                2484 us         2490 us          320
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create<3, ParExec>/1000000                              25830 us        24554 us           28
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/10              0.684 us        0.680 us       896000
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/20               1.31 us         1.31 us       560000
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/50               2.27 us         2.29 us       320000
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/100              4.30 us         4.24 us       165926
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/1000             35.3 us         35.3 us        19478
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/10000             536 us          530 us         1120
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/100000           5686 us         5580 us          112
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/1000000         63579 us        65341 us           11
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/10               1.51 us         1.33 us       448000
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/20               2.79 us         2.43 us       263529
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/50               9.27 us         7.95 us        74667
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/100              18.1 us         13.6 us        44800
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/1000             70.9 us         64.2 us        11200
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/10000             349 us          337 us         2133
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/100000           2457 us         2404 us          299
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/1000000         23894 us        23958 us           30
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::PickSearch/100                                            157 ns          160 ns      4977778
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::PickSearch/1000                                           188 ns          193 ns      3733333
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::PickSearch/10000                                          770 ns          767 ns      1120000
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::PickSearch/100000                                        8412 ns         8510 ns       112000
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::RangeSearch/100                                           102 ns          100 ns      7466667
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::RangeSearch/1000                                          129 ns          129 ns      4977778
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::RangeSearch/10000                                         722 ns          732 ns       896000
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::RangeSearch/100000                                       7504 ns         7533 ns       112000
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::FrustumCulling/1000                                     0.239 us        0.240 us      2800000
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::FrustumCulling/10000                                     1.58 us         1.60 us       448000
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::CollisionDetection<SeqExec>/100                          3.70 us         3.69 us       194783
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::CollisionDetection<SeqExec>/1000                         76.1 us         75.0 us         8960
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::CollisionDetection<SeqExec>/10000                        3890 us         3928 us          179
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::CollisionDetection<SeqExec>/100000                     101107 us       102679 us            7
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::CollisionDetection<ParExec>/100                          4.16 us         4.17 us       172308
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::CollisionDetection<ParExec>/1000                         76.7 us         76.7 us         8960
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::CollisionDetection<ParExec>/10000                        1162 us         1011 us          896
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::CollisionDetection<ParExec>/100000                      35713 us        21341 us           41
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::CollisionDetection__WithOtherTree/100                    6.52 us         6.56 us       112000
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::CollisionDetection__WithOtherTree/1000                   63.6 us         64.2 us        11200
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::CollisionDetection__WithOtherTree/10000                  1711 us         1728 us          407
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::CollisionDetection__WithOtherTree/100000                34450 us        34801 us           22
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::RayIntersectedFirst/100                                 0.375 us        0.377 us      1866667
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::RayIntersectedFirst/1000                                 1.07 us         1.05 us       640000
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::RayIntersectedFirst/10000                                5.35 us         5.44 us       112000
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::RayIntersectedFirst/100000                               58.5 us         58.6 us        11200
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::RayIntersectedAll/100                                   0.381 us        0.375 us      1792000
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::RayIntersectedAll/1000                                   1.13 us         1.12 us       640000
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::RayIntersectedAll/10000                                  6.07 us         5.94 us       100000
Benchmarks::StaticOrthoTreeBox__MinPoint_Regular_WithoutReverseMap::RayIntersectedAll/100000                                 70.4 us         71.1 us        11200
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create<3, SeqExec>/10                                     0.652 us        0.656 us      1120000
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create<3, SeqExec>/20                                      1.24 us         1.25 us       640000
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create<3, SeqExec>/50                                      2.06 us         2.04 us       344615
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create<3, SeqExec>/100                                     4.21 us         4.26 us       172308
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create<3, SeqExec>/1000                                    39.2 us         39.3 us        18667
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create<3, SeqExec>/10000                                    594 us          586 us         1120
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create<3, SeqExec>/100000                                  6718 us         6836 us          112
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create<3, SeqExec>/1000000                                75309 us        74653 us            9
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create<3, ParExec>/10                                      1.39 us         1.29 us       497778
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create<3, ParExec>/20                                      2.39 us         2.39 us       320000
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create<3, ParExec>/50                                      8.62 us         7.11 us        74667
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create<3, ParExec>/100                                     15.3 us         12.6 us        44800
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create<3, ParExec>/1000                                    76.6 us         68.0 us         8960
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create<3, ParExec>/10000                                    445 us          420 us         1673
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create<3, ParExec>/100000                                  3443 us         3526 us          195
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create<3, ParExec>/1000000                                34006 us        32812 us           20
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/10                0.654 us        0.642 us      1120000
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/20                 1.22 us         1.23 us       560000
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/50                 2.01 us         2.00 us       320000
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/100                4.21 us         4.35 us       172308
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/1000               38.2 us         37.5 us        17920
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/10000               592 us          609 us         1000
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/100000             6711 us         6836 us          112
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/1000000           74756 us        72917 us            9
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/10                 1.38 us         1.26 us       497778
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/20                 2.47 us         2.29 us       320000
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/50                 9.54 us         8.51 us       112000
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/100                16.9 us         14.2 us        40727
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/1000               74.8 us         69.8 us         8960
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/10000               411 us          377 us         1948
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/100000             3498 us         3447 us          204
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/1000000           34429 us        34375 us           20
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::PickSearch/100                                              182 ns          176 ns      3733333
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::PickSearch/1000                                             197 ns          197 ns      3733333
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::PickSearch/10000                                            330 ns          330 ns      2133333
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::PickSearch/100000                                           567 ns          558 ns      1120000
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::RangeSearch/100                                             131 ns          129 ns      4977778
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::RangeSearch/1000                                            195 ns          190 ns      3446154
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::RangeSearch/10000                                           633 ns          628 ns       896000
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::RangeSearch/100000                                         5993 ns         5859 ns       112000
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::FrustumCulling/1000                                       0.188 us        0.188 us      3733333
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::FrustumCulling/10000                                      0.216 us        0.213 us      3446154
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::CollisionDetection<SeqExec>/100                            3.78 us         3.85 us       194783
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::CollisionDetection<SeqExec>/1000                           65.6 us         67.2 us        10000
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::CollisionDetection<SeqExec>/10000                          3440 us         3448 us          213
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::CollisionDetection<SeqExec>/100000                        94300 us        93750 us            9
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::CollisionDetection<ParExec>/100                            4.18 us         3.91 us       160000
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::CollisionDetection<ParExec>/1000                           65.4 us         67.0 us        11200
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::CollisionDetection<ParExec>/10000                           851 us          663 us          896
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::CollisionDetection<ParExec>/100000                        30668 us        21875 us           30
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::CollisionDetection__WithOtherTree/100                      8.45 us         8.37 us        89600
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::CollisionDetection__WithOtherTree/1000                     62.1 us         61.4 us        11200
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::CollisionDetection__WithOtherTree/10000                    2506 us         2567 us          280
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::CollisionDetection__WithOtherTree/100000                  42474 us        42969 us           16
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::RayIntersectedFirst/100                                   0.421 us        0.426 us      1723077
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::RayIntersectedFirst/1000                                  0.735 us        0.739 us      1120000
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::RayIntersectedFirst/10000                                  1.64 us         1.64 us       448000
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::RayIntersectedFirst/100000                                 4.76 us         4.81 us       149333
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::RayIntersectedAll/100                                     0.401 us        0.399 us      1723077
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::RayIntersectedAll/1000                                    0.646 us        0.645 us       896000
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::RayIntersectedAll/10000                                    1.58 us         1.57 us       448000
Benchmarks::StaticOrthoTreeBox__MinPoint_Loose_WithoutReverseMap::RayIntersectedAll/100000                                   6.45 us         6.41 us       100000
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create<3, SeqExec>/10                                        0.787 us        0.774 us       746667
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create<3, SeqExec>/20                                         1.77 us         1.76 us       373333
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create<3, SeqExec>/50                                         3.15 us         3.14 us       224000
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create<3, SeqExec>/100                                        5.77 us         5.94 us       100000
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create<3, SeqExec>/1000                                       43.1 us         43.3 us        16593
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create<3, SeqExec>/10000                                       605 us          600 us         1120
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create<3, SeqExec>/100000                                     6308 us         6417 us          112
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create<3, SeqExec>/1000000                                   84711 us        82589 us            7
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create<3, ParExec>/10                                         1.54 us         1.54 us       497778
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create<3, ParExec>/20                                         3.51 us         3.22 us       213333
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create<3, ParExec>/50                                         8.95 us         8.37 us        89600
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create<3, ParExec>/100                                        16.2 us         15.7 us        49778
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create<3, ParExec>/1000                                       91.0 us         82.0 us         8960
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create<3, ParExec>/10000                                       466 us          411 us         1445
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create<3, ParExec>/100000                                     2979 us         2790 us          280
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create<3, ParExec>/1000000                                   31145 us        27344 us           24
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/10                   0.792 us        0.785 us       896000
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/20                    1.80 us         1.80 us       407273
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/50                    3.14 us         3.15 us       213333
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/100                   5.74 us         5.58 us       112000
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/1000                  43.7 us         43.4 us        16186
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/10000                  604 us          600 us         1120
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/100000                6430 us         6278 us          112
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/1000000              84690 us        82589 us            7
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/10                    1.54 us         1.54 us       497778
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/20                    3.58 us         3.61 us       203636
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/50                    8.78 us         7.74 us        74667
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/100                   16.4 us         15.9 us        37333
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/1000                  91.4 us         71.1 us         7467
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/10000                  463 us          429 us         1493
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/100000                2971 us         2761 us          249
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/1000000              30070 us        30599 us           24
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::PickSearch/100                                                 158 ns          157 ns      4480000
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::PickSearch/1000                                                191 ns          197 ns      3733333
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::PickSearch/10000                                               785 ns          795 ns      1120000
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::PickSearch/100000                                             8613 ns         8580 ns        74667
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::RangeSearch/100                                                120 ns          120 ns      5600000
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::RangeSearch/1000                                               145 ns          144 ns      4977778
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::RangeSearch/10000                                              700 ns          698 ns      1120000
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::RangeSearch/100000                                            7438 ns         7499 ns        89600
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::FrustumCulling/1000                                          0.210 us        0.210 us      3200000
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::FrustumCulling/10000                                          1.59 us         1.60 us       497778
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::CollisionDetection<SeqExec>/100                               3.72 us         3.68 us       186667
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::CollisionDetection<SeqExec>/1000                              76.3 us         76.7 us         8960
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::CollisionDetection<SeqExec>/10000                             3907 us         3841 us          179
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::CollisionDetection<SeqExec>/100000                          100675 us       100446 us            7
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::CollisionDetection<ParExec>/100                               4.11 us         4.14 us       165926
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::CollisionDetection<ParExec>/1000                              75.8 us         75.0 us         8960
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::CollisionDetection<ParExec>/10000                             1166 us          952 us          640
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::CollisionDetection<ParExec>/100000                           35234 us        21484 us           32
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::CollisionDetection__WithOtherTree/100                         5.03 us         5.00 us       100000
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::CollisionDetection__WithOtherTree/1000                        49.6 us         51.6 us        10000
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::CollisionDetection__WithOtherTree/10000                       1246 us         1256 us          560
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::CollisionDetection__WithOtherTree/100000                     29814 us        29830 us           22
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::RayIntersectedFirst/100                                      0.343 us        0.337 us      1947826
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::RayIntersectedFirst/1000                                     0.917 us        0.900 us       746667
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::RayIntersectedFirst/10000                                     4.84 us         5.00 us       100000
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::RayIntersectedFirst/100000                                    56.2 us         56.2 us        10000
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::RayIntersectedAll/100                                        0.350 us        0.353 us      2036364
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::RayIntersectedAll/1000                                       0.964 us        0.963 us       746667
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::RayIntersectedAll/10000                                       5.49 us         5.62 us       100000
Benchmarks::StaticOrthoTreeBox__MBR_Regular_WithoutReverseMap::RayIntersectedAll/100000                                      73.3 us         72.5 us        11200
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create<3, SeqExec>/10                                          0.794 us        0.767 us       896000
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create<3, SeqExec>/20                                           1.72 us         1.71 us       448000
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create<3, SeqExec>/50                                           3.29 us         3.07 us       224000
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create<3, SeqExec>/100                                          6.23 us         6.00 us       112000
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create<3, SeqExec>/1000                                         51.4 us         50.0 us        10000
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create<3, SeqExec>/10000                                         698 us          698 us          896
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create<3, SeqExec>/100000                                       8360 us         7986 us           90
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create<3, SeqExec>/1000000                                    110011 us       109375 us            6
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create<3, ParExec>/10                                           1.52 us         1.43 us       448000
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create<3, ParExec>/20                                           3.38 us         3.30 us       213333
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create<3, ParExec>/50                                           9.06 us         8.30 us        64000
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create<3, ParExec>/100                                          16.1 us         15.1 us        74667
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create<3, ParExec>/1000                                          110 us         99.4 us         8960
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create<3, ParExec>/10000                                         570 us          558 us         1120
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create<3, ParExec>/100000                                       4013 us         3844 us          187
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create<3, ParExec>/1000000                                     42310 us        41118 us           19
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/10                     0.795 us        0.715 us       896000
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/20                      1.76 us         1.72 us       373333
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/50                      3.72 us         3.57 us       179200
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/100                     7.31 us         7.25 us       112000
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/1000                    56.1 us         55.8 us        11200
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/10000                    723 us          715 us          896
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/100000                  8024 us         7812 us           90
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create__OversizedModelspace<3, SeqExec>/1000000               108898 us       106771 us            6
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/10                      1.49 us         1.35 us       497778
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/20                      3.29 us         3.11 us       235789
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/50                      8.58 us         7.95 us        74667
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/100                     16.3 us         15.1 us        49778
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/1000                     110 us          105 us         6400
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/10000                    544 us          516 us         1000
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/100000                  4055 us         3997 us          172
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::Create__OversizedModelspace<3, ParExec>/1000000                40963 us        41667 us           18
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::PickSearch/100                                                   161 ns          157 ns      4480000
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::PickSearch/1000                                                  166 ns          165 ns      4072727
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::PickSearch/10000                                                 219 ns          215 ns      3200000
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::PickSearch/100000                                                312 ns          300 ns      2240000
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::RangeSearch/100                                                  108 ns          107 ns      7466667
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::RangeSearch/1000                                                 116 ns          117 ns      6400000
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::RangeSearch/10000                                                162 ns          164 ns      4480000
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::RangeSearch/100000                                               397 ns          393 ns      1866667
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::FrustumCulling/1000                                            0.163 us        0.167 us      4480000
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::FrustumCulling/10000                                           0.219 us        0.220 us      3200000
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::CollisionDetection<SeqExec>/100                                 3.84 us         3.53 us       194783
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::CollisionDetection<SeqExec>/1000                                67.2 us         60.0 us        11200
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::CollisionDetection<SeqExec>/10000                               3519 us         2934 us          213
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::CollisionDetection<SeqExec>/100000                             97176 us        73661 us            7
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::CollisionDetection<ParExec>/100                                 4.11 us         3.88 us       213333
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::CollisionDetection<ParExec>/1000                                66.5 us         67.0 us        11200
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::CollisionDetection<ParExec>/10000                                861 us          575 us          896
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::CollisionDetection<ParExec>/100000                             30974 us        21959 us           37
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::CollisionDetection__WithOtherTree/100                           4.89 us         5.00 us       100000
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::CollisionDetection__WithOtherTree/1000                          35.0 us         34.5 us        20364
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::CollisionDetection__WithOtherTree/10000                          812 us          795 us         1120
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::CollisionDetection__WithOtherTree/100000                       18084 us        17736 us           37
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::RayIntersectedFirst/100                                        0.281 us        0.272 us      2357895
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::RayIntersectedFirst/1000                                       0.330 us        0.335 us      2240000
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::RayIntersectedFirst/10000                                      0.586 us        0.586 us      1120000
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::RayIntersectedFirst/100000                                      1.16 us         1.12 us       640000
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::RayIntersectedAll/100                                          0.290 us        0.289 us      2488889
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::RayIntersectedAll/1000                                         0.334 us        0.337 us      2133333
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::RayIntersectedAll/10000                                        0.614 us        0.614 us      1120000
Benchmarks::StaticOrthoTreeBox__MBR_Loose_WithoutReverseMap::RayIntersectedAll/100000                                        2.13 us         2.10 us       320000
`;
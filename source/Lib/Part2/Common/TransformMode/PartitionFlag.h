#ifndef JPLM_LIB_PART2_COMMON_TRANSFORMMODE_PARTITION_FLAG_H__
#define JPLM_LIB_PART2_COMMON_TRANSFORMMODE_PARTITION_FLAG_H__

enum class PartitionFlag {
  transform = 0,
  spatialSplit = 1,
  viewSplit = 2
};  //Table C.30


inline std::ostream& operator<<(std::ostream& os, PartitionFlag partition_flag) {
    switch (partition_flag) {
      case PartitionFlag::transform:
        os << 'T';
        break;
      case PartitionFlag::spatialSplit:
        os << 'S';
        break;
      case PartitionFlag::viewSplit:
        os << 'V';
        break;
      default:
        os << '?';
        break;
    }
    return os;
}

#endif /* end of include guard: JPLM_LIB_PART2_COMMON_TRANSFORMMODE_PARTITION_FLAG_H__ */
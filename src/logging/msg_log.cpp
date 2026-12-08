#include "fenix/logging/op_log.h"
#include "fenix/logging/serialize.h"
#include "fenix/mpixx/datatype.hpp"

using namespace fenix::mpixx;

template <typename T>
struct MPIObjectRecords {
  void add(T obj) {
    if (!has(obj)) records.push_back({next_idx(), obj});
  }

  int find(const T& o) {
    for (auto& [idx, obj] : records)
      if (o == obj) return idx;
    fatal_print("Using unrecorded MPI_Type or MPI_Op %p\n", o);
  }
  T find(const int& i) {
    for (auto& [idx, obj] : records)
      if (i == idx) return obj;
    fatal_print("Recovering unrecorded MPI_Datatype or MPI_Op with id %d\n", i);
  }

  bool has(const T& o) {
    for (auto& [idx, obj] : records)
      if (o == obj) return true;
    return false;
  }
  bool has(const int& i) {
    for (auto& [idx, obj] : records)
      if (i == idx) return true;
    return false;
  }

 private:
  int next_idx() { return records.empty() ? 0 : records.back().first + 1; }
  std::vector<std::pair<int, T>> records;
};

MPIObjectRecords<MPI_Op> mpi_ops;

namespace fenix::logging {

void record_mpi_op(MPI_Op o) { mpi_ops.add(o); }

void init_mpi_records() {
  const std::vector<MPI_Op> builtin_mpi_ops = {
    MPI_MAX, MPI_MIN, MPI_SUM,  MPI_PROD, MPI_LAND,   MPI_BAND,
    MPI_LOR, MPI_BOR, MPI_LXOR, MPI_BXOR, MPI_MAXLOC, MPI_MINLOC
  };
  if (!mpi_ops.has(builtin_mpi_ops.back()))
    for (auto& op : builtin_mpi_ops) record_mpi_op(op);
}
} //namespace fenix::logging

namespace fenix::logging::serialize {
void write(std::ostream& s, const MPI_Datatype& d) {
  write(s, mpixx::Datatype(d).serialize());
}
void write(std::ostream& s, const MPI_Op& o) { write<int>(s, mpi_ops.find(o)); }
void read(std::istream& s, MPI_Datatype& d) {
  auto dt = read<std::vector<uint8_t>>(s);
  d      = mpixx::Datatype::deserialize(dt).get();
}
void read(std::istream& s, MPI_Op& o) {
  int id = read<int>(s);
  o      = mpi_ops.find(id);
}
} //namespace fenix::logging::serialize

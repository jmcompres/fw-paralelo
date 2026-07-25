#include "mpi.h"
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <random>
#include <vector>

using namespace std;

int main(int argc, char *argv[]) {
  int n,rank,size;
  vector<int> d, d_local, fila_pivote_k;
  vector<int> cantidades_distribuciones, indices_distribuciones;
  long long checksum, checksum_local;

  MPI_Init(&argc, &argv);
  MPI_Comm_size(MPI_COMM_WORLD, &size);
  MPI_Comm_rank(MPI_COMM_WORLD, &rank);

  if (argc < 2) {
    if (rank == 0) {
      cout<<"Uso: "<<argv[0]<<" <N>"<<endl;
    }
    MPI_Finalize();
    return 1;
  }

  n = atoi(argv[1]);
  if (n<=0) {
    MPI_Finalize();
    return 1;
  }
  const int INF = 1000000000;

  if (rank == 0) {
    d.resize(n*n);
    mt19937 gen(42);
    uniform_int_distribution<int> peso(5,120);
    uniform_real_distribution<double> u(0.0,1.0);

    for (int i = 0; i<n; i++) {
      for (int j = 0; j<n; j++) {
        if (i==j) d[i*n + j] = 0;
        else if (u(gen) < 0.02) d[i*n + j] = peso(gen);
        else d[i*n + j] = INF;
      }
    }

    cantidades_distribuciones.resize(size);
    indices_distribuciones.resize(size);
    indices_distribuciones[0] = 0;
    for (int i = 0; i<size; i++) {
      cantidades_distribuciones[i] = (n/size + ((i<n%size)?1:0))*n;
      if (i!=0) indices_distribuciones[i] = indices_distribuciones[i-1] + cantidades_distribuciones[i-1];
    }
  }

  int filas_rank_actual = n/size + ((rank<n%size)?1:0);
  d_local.resize(filas_rank_actual*n);
  fila_pivote_k.resize(n);

  MPI_Scatterv(d.data(), cantidades_distribuciones.data(), indices_distribuciones.data(), MPI_INT, d_local.data(), filas_rank_actual*n, MPI_INT, 0, MPI_COMM_WORLD);
  if (rank == 0) {
    vector<int>().swap(d);
    vector<int>().swap(cantidades_distribuciones);
  }

  MPI_Barrier(MPI_COMM_WORLD);
  double t_inicio = MPI_Wtime();

  for (int k = 0; k<n; k++) {
    int dueno_k_actual = (( k >= (n/size + 1)*(n%size))? n%size + (k - (n/size + 1)*(n%size))/(n/size) : k/(n/size+1) );
    int inddice_relativo = (( k>=(n/size + 1)*(n%size))? (k-(n/size+1)*(n%size))%(n/size) : k%(n/size+1));
    if (rank == dueno_k_actual) {
      copy(d_local.begin()+inddice_relativo*n, d_local.begin()+inddice_relativo*n+n, fila_pivote_k.begin());
    }
    MPI_Bcast(fila_pivote_k.data(), n, MPI_INT, dueno_k_actual, MPI_COMM_WORLD);

    for (int i = 0; i<filas_rank_actual; i++) {
      for (int j = 0; j<n; j++) {
        if (d_local[i*n + k] != INF && fila_pivote_k[j]!=INF) {
          if (d_local[i*n + k] + fila_pivote_k[j] < d_local[i*n + j]) {
            d_local[i*n + j] = d_local[i*n + k] + fila_pivote_k[j];
          }
        }
      }
    }
  }

  MPI_Barrier(MPI_COMM_WORLD);
  double t_fin = MPI_Wtime();

  checksum_local = 0;
  for (int i = 0; i<filas_rank_actual; i++) {
    for (int j = 0; j<n; j++) {
      checksum_local += ((d_local[i*n + j]!=INF)?d_local[i*n + j]:0);
    }
  }
  MPI_Reduce(&checksum_local, &checksum, 1, MPI_LONG_LONG, MPI_SUM, 0, MPI_COMM_WORLD);

  if (rank == 0) {
    cout<<fixed<<setprecision(6)<<"- Tiempo: "<<(t_fin - t_inicio)<<" s"<<endl;
    cout<<"- Checksum: "<<checksum<<endl;
    if (d_local[n-1]!=INF) {
      cout<<"- Tiempo minimo entre el punto 0 y el N-1: "<<d_local[n-1]<<endl;
    }
    else {
      cout<<"- El punto 0 y el N-1 no se alcanzan"<<endl;
    }
  }

  int maxi=-1, maxj=-1;
  int max_dist = -1;
  for (int i = 0; i<filas_rank_actual; i++) {
    for (int j = 0; j<n; j++) {
      if (d_local[i*n + j]!=INF && d_local[i*n + j] > max_dist) {
        maxi = i, maxj = j;
        max_dist = d_local[i*n + j];
      }
    }
  }
  vector<int> maxs;
  int ind_max;
  if (rank == 0) {
    maxs.resize(size);
  }
  MPI_Gather(&max_dist, 1, MPI_INT, maxs.data(), 1, MPI_INT, 0, MPI_COMM_WORLD);
  if (rank == 0) {
    ind_max = 0;
    int max_max = -1;
    for (int i = 0; i<size; i++) {
      if (maxs[i]!=-1 && maxs[i]>max_max) {
        ind_max = i;
        max_max = maxs[i];
      }
    }
  }
  MPI_Bcast(&ind_max, 1, MPI_INT, 0, MPI_COMM_WORLD);
  if (rank == ind_max) {
    int maxi_global = maxi + min(rank,n%size)*(n/size + 1) + max(0,rank-(n%size))*(n/size);
    int maxj_global = maxj;
    if (max_dist != -1) {
      cout<<"- Maxima distancia: "<<max_dist<<" -> entre los puntos "<<maxi_global<<" y "<<maxj_global<<endl;
    }
    else {
      cout<<"- No hubo distancia maxima (ningun punto se alcanzo)"<<endl;
    }
  }

  MPI_Finalize();

  return 0;
}

#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <random>
#include <vector>
#include <chrono>

using namespace std;

int main(int argc, char *argv[]) {
  vector<int> d;
  long long checksum;
  int n;

  if (argc < 2) {
    cout<<"Uso: "<<argv[0]<<" <N>"<<endl;
    return 1;
  }
  n = atoi(argv[1]);
  if (n<=0) {
    return 1;
  }
  const int INF = 1000000000;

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

  auto t_inicio = chrono::high_resolution_clock::now();

  for (int k = 0; k<n; k++) {
    for (int i = 0; i<n; i++) {
      for (int j = 0; j<n; j++) {
        if (d[i*n + k] != INF && d[k*n + j]!=INF) {
          if (d[i*n + k] + d[k*n + j] < d[i*n + j]) {
            d[i*n + j] = d[i*n + k] + d[k*n+j];
          }
        }
      }
    }
  }

  auto t_fin = chrono::high_resolution_clock::now();
  double tiempo = chrono::duration<double>(t_fin - t_inicio).count(); 

  checksum = 0;
  for (int i = 0; i<n; i++) {
    for (int j = 0; j<n; j++) {
      checksum += ((d[i*n + j]!=INF)?d[i*n + j]:0);
    }
  }

  cout<<fixed<<setprecision(6)<<"- Tiempo: "<<tiempo<<" s"<<endl;
  cout<<"- Checksum: "<<checksum<<endl;
  if (d[n-1]!=INF) {
    cout<<"- Tiempo minimo entre el punto 0 y el N-1: "<<d[n-1]<<endl;
  }
  else {
    cout<<"- El punto 0 y el N-1 no se alcanzan"<<endl;
  }

  int maxi=-1, maxj=-1;
  int max_dist = -1;
  for (int i = 0; i<n; i++) {
    for (int j = 0; j<n; j++) {
      if (d[i*n + j]!=INF && d[i*n + j] > max_dist) {
        maxi = i, maxj = j;
        max_dist = d[i*n + j];
      }
    }
  }

  if (maxi!=-1 && maxj!=-1) {
    cout<<"- Maxima distancia: "<<max_dist<<" -> entre los puntos "<<maxi<<" y "<<maxj<<endl;
  }
  else {
    cout<<"- No hubo distancia maxima (ningun punto se alcanzo)"<<endl;
  }

  return 0;
}


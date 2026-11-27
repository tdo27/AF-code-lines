/*
Observatie: Fiecare functie primeste un singur pointer de tip Operation. Cand union apeleaza find, ii trimite
operatia de Union, deci acele find-uri se numara doar la UNION. Find-urile apelate direct din Kruskal se numara la FIND.

Ideea de baza

	O multime disjuncta este reprezentata ca o padure de arbori: fiecare arbore este o multime, iar radacina lui
este reprezentantul multimii. Fiecare nod retine parintele (radacina are parent = ea insasi) si rank-ul, adica o
limita superioara a inaltimii subarborelui sau.

1. Operatiile pe multimi disjuncte

	MAKE_SET - nodul devine o multime noua: parent = el insusi, rank = 0 => O(1).

	FIND_SET - urca din parinte in parinte pana la radacina. Path compression: la intoarcerea din recursivitate
fiecare nod de pe drum este legat direct de radacina, deci urmatoarele cautari sunt mai scurte. Rank-ul nu se
modifica.

	UNION - gaseste radacinile celor doua multimi si le leaga (LINK din Cormen 21.3). Union by rank: radacina cu
rank mai mic devine copilul celei cu rank mai mare, iar rank-ul creste cu 1 doar cand cele doua sunt egale.
Find-urile facute in union se numara la UNION (ii trimit operatia de Union).

	Cu ambele euristici, m operatii pe n elemente costa O(m * alfa(n)), unde alfa(n) <= 4 pentru orice n
practic => fiecare operatie este aproape O(1).

2. Kruskal

	Fiecare nod devine o multime (MAKE_SET), muchiile se sorteaza crescator dupa pondere (quick sort Lomuto, care
nu se numara), apoi se parcurg in ordine: daca capetele sunt in multimi diferite (FIND_SET), muchia intra in
arbore si multimile se reunesc (UNION). Ne oprim dupa |V| - 1 muchii => O(E log E), dominat de sortare.

	Graful aleator este conex din constructie: nodul i se leaga de un nod aleator dintre 0..i-1 (arbore), apoi se
adauga muchii aleatoare pana la 4n, fara bucle si fara duplicate (verificate in lista de adiacenta). Ponderile
sunt intre 1 si 2911, generate cu FillRandomArray.

Interpretarea graficului (operatii = atribuiri + comparatii, media pe 5 teste, n = 100..10.000, 4n muchii)

	Observatie: toate cele 3 serii cresc liniar. FIND este cea mai mare (~290.000 la n = 10.000), apoi UNION
(~96.000), apoi MAKE (exact 20.000). Doar FIND are mici oscilatii.
	Explicatie: MAKE_SET se apeleaza de exact n ori, cu 2 atribuiri => 2n. UNION se apeleaza de exact n - 1 ori,
cu cost aproape constant (~9 operatii) => dreapta. FIND_SET se apeleaza de 2 ori pentru fiecare muchie
verificata, iar numarul de muchii verificate pana la |V| - 1 alese depinde de graful aleator => oscilatii.
Costul pe apel ramane aproape constant (alfa(n)), de aceea curbele sunt liniare si nu n log n.
*/

#include "disjoint_sets.h"

#include "catch2.hpp"
#include <iostream>
#include <vector>

using namespace std;

#define MAX_SIZE 10000
#define STEP_SIZE 100
#define TEST 5

// O(e*log(e))
//

namespace lab08
{
	/**
	 * @brief A node in the disjoint set data structure.
	 */
	struct Node
	{
		int rank, key;  // rank = limita superioara a inaltimii arborelui, key = id-ul nodului
		Node* parent;   // parintele in arbore (radacina are parent = ea insasi)
	};

	/**
	 * @brief An edge in a graph.
	 */
	struct Edge
	{
		int price;
		Node* x;
		Node* y; // (x,y) capete muchie
	};

	/**
	 * @brief A graph structure.
	 */
	struct Graph
	{
		int nrNodes, nrEdges; // cardinal(V), cardinal(E)
		Node** nodes;
		Edge** edges;
	};


	void makeSet(Node* x, Operation* op)
	{
		x->rank = 0;
		x->parent = x;

		// rank + parent - 2 atr
		if (op)
			op->count(2);
	}

	// op = opFind cand e apelat din Kruskal, op = opUnion cand e apelat din union
	Node* findSet(Node* x, Operation* op) // gaseste root cu path compression
	{
		// path compression: fiecare nod de pe drumul x -> radacina ajunge sa pointeze direct la radacina
		// rank-ul NU se modifica (ramane doar o limita superioara a inaltimii)
		if (x->parent != x)
			x->parent = findSet(x->parent, op);

		// cmp + atr
		if (op)
			op->count(2);

		return x->parent;
	}

	// union by rank
	void unionSets(Node* x, Node* y, Operation* opUnion)
	{
		// find-urile din union primesc aceeasi operatie (opUnion) => se numara doar la UNION
		Node* pX = findSet(x, opUnion);
		Node* pY = findSet(y, opUnion);

		// cmp if
		if (opUnion)
			opUnion->count();

		if (pX != pY) {
			// cmp if rank + atr parent din if/else
			if (opUnion)
				opUnion->count(2);

			// radacina cu rank mai mic pointeaza spre cea cu rank mai mare (LINK - Cormen 21.3)
			if (pX->rank > pY->rank) {
				pY->parent = pX;
			}
			else {
				pX->parent = pY;

				// cmp rank egal
				if (opUnion)
					opUnion->count();

				// doar la rank-uri egale creste inaltimea arborelui rezultat
				if (pX->rank == pY->rank) {
					pY->rank++;
					// atr rank
					if (opUnion)
						opUnion->count();
				}
			}
		}
	}

	// ===================== sortare - nu se numara op pe ea
	int partition_Lomuto(Graph* root, int l, int r) {
		int pivot = root->edges[r]->price;
		int i = l - 1;

		for (int j = l; j <= r - 1; j++) {

			if (root->edges[j]->price <= pivot) {
				i++;
				Edge* aux = root->edges[j];
				root->edges[j] = root->edges[i];
				root->edges[i] = aux;
			}
		}

		Edge* aux = root->edges[r];
		root->edges[r] = root->edges[i + 1];
		root->edges[i + 1] = aux;
		return i + 1;
	}

	void quick_Lomuto(Graph* root, int l, int r) {
		if (l < r) {
			int pivot = partition_Lomuto(root, l, r);

			quick_Lomuto(root, l, pivot - 1);
			quick_Lomuto(root, pivot + 1, r);
		}
	}

	void quickSort(Graph* root)
	{
		// prin Lomuto
		quick_Lomuto(root, 0, root->nrEdges - 1);
	}
	// ===================== sortare

	// la sortare pentru e*log(e) se foloseste quick sort, heap sort - cmp pe ponderi, swap pe muchii
	// toate nodurile sunt unite => am adaugat cardinal(V) - 1 muchii, unde V multimea nodurilor - eficientizare Kruskal
	Edge* kruskal(Graph* graph, int* mstSize, Operation* opFind, Operation* opUnion, Operation* opMake)
	{
		*mstSize = 0; // nr de muchii adaugate - Kruskal se opreste la V - 1
		int maxMst = graph->nrNodes > 1 ? graph->nrNodes - 1 : 1;
		Edge* newEdges = new Edge[maxMst];

		// 1) fiecare nod formeaza o multime
		for (int i = 0; i < graph->nrNodes; i++)
			makeSet(graph->nodes[i], opMake);

		// 2) sortare price muchii crescator
		quickSort(graph);

		// 3) parcurgem muchiile in ordine crescatoare
		for (int i = 0; i < graph->nrEdges && *mstSize < graph->nrNodes - 1; i++) {
			Edge* e = graph->edges[i];

			// nu exista drum intre x si y <=> sunt in multimi diferite
			if (findSet(e->x, opFind) != findSet(e->y, opFind)) {
				newEdges[(*mstSize)++] = *e; // copiem muchia (newEdges e vector de Edge, nu de Edge*)
				unionSets(e->x, e->y, opUnion);
			}
		}

		return newEdges;
	}


	const int MAX_WEIGHT = 2911; // ponderi intre 1 si 2911 (din cerinta)

	// aloca graful cu numVertices noduri si loc pentru maxEdges muchii (initial 0 muchii)

	Graph* allocGraph(int numVertices, int maxEdges)
	{
		Graph* g = new Graph;
		g->nrNodes = numVertices;
		g->nrEdges = 0;
		g->nodes = new Node*[numVertices];
		g->edges = new Edge*[maxEdges > 0 ? maxEdges : 1];

		for (int i = 0; i < numVertices; i++) {
			g->nodes[i] = new Node;
			g->nodes[i]->key = i;
			g->nodes[i]->rank = 0;
			g->nodes[i]->parent = g->nodes[i];
		}
		return g;
	}

	void addEdge(Graph* g, int u, int v, int price)
	{
		Edge* e = new Edge;
		e->price = price;
		e->x = g->nodes[u];
		e->y = g->nodes[v];
		g->edges[g->nrEdges++] = e;
	}

	void freeGraph(Graph* g)
	{
		for (int i = 0; i < g->nrNodes; i++)
			delete g->nodes[i];
		for (int i = 0; i < g->nrEdges; i++)
			delete g->edges[i];
		delete[] g->nodes;
		delete[] g->edges;
		delete g;
	}

	// verificare muchie duplicat in lista de adiacenta - O(grad(u))
	bool hasEdge(const vector<vector<int>>& adj, int u, int v)
	{
		for (int w : adj[u])
			if (w == v)
				return true;
		return false;
	}

	// graf conex, neorientat, aleatoriu, cu ponderi in [1, maxWeight]
	// toate valorile aleatoare sunt generate cu FillRandomArray din Profiler.h
	Graph* createRandomGraph(int numVertices, int numEdges, int maxWeight)
	{
		// nu pot exista mai mult de n(n-1)/2 muchii si trebuie minim n-1 pentru conexitate
		long long maxPossible = (long long)numVertices * (numVertices - 1) / 2;
		if (numEdges > maxPossible)
			numEdges = (int)maxPossible;
		if (numEdges < numVertices - 1)
			numEdges = numVertices - 1;

		Graph* g = allocGraph(numVertices, numEdges);
		if (numEdges == 0)
			return g;

		vector<vector<int>> adj(numVertices); // eficient - prin lista de adiacenta

		// ponderile tuturor muchiilor, generate o singura data
		vector<int> weights(numEdges);
		FillRandomArray(weights.data(), numEdges, 1, maxWeight);

		// 1) + 2) graful se face conex din constructie: construim un arbore aleator
		// nodul i se leaga de un nod aleator deja conectat (0..i-1) => toate nodurile sunt intr-o componenta
		for (int i = 1; i < numVertices; i++) {
			int j = 0;
			if (i > 1)
				FillRandomArray(&j, 1, 0, i - 1);

			addEdge(g, i, j, weights[g->nrEdges]);
			adj[i].push_back(j);
			adj[j].push_back(i);
		}

		// 3) completam cu muchii random pana la numEdges
		// fara muchie de la nod la el insusi si fara duplicate
		while (g->nrEdges < numEdges) {
			int missing = numEdges - g->nrEdges;
			vector<int> us(missing), vs(missing);
			FillRandomArray(us.data(), missing, 0, numVertices - 1);
			FillRandomArray(vs.data(), missing, 0, numVertices - 1);

			for (int k = 0; k < missing; k++) {
				int u = us[k], v = vs[k];
				if (u == v || hasEdge(adj, u, v))
					continue;
				addEdge(g, u, v, weights[g->nrEdges]);
				adj[u].push_back(v);
				adj[v].push_back(u);
			}
		}

		return g;
	}

	// un graf conex, neorientat + aleatoriu
	// 1) verificare daca graf este conex sau nu
	// 2) daca nu => se face conex
	// 3) completat cu muchii pana la acel 4*n din cerinta
	// cu muchie random (cu pondere random controlat - modulo ceva) + verificare sa nu fie muchie duplicat + sa nu fie muchie de la el la el
	// => se poate verifica fiecare muchie in parte (nu trebuie eficient)
	// eficient - prin lista de adiacenta
	Graph* createGraph(int numVertices, int numEdges)
	{
		return createRandomGraph(numVertices, numEdges, MAX_WEIGHT);
	}



	void printSets(Node** nodes, int n)
	{
		for (int i = 0; i < n; i++)
			cout << "Node: " << nodes[i]->key << "; Rep: " << findSet(nodes[i])->key << "\n";
		cout << "\n";
	}

	void printEdge(const Edge* e)
	{
		cout << "N1: " << e->x->key << ", N2: " << e->y->key << ", Weight: " << e->price << "\n";
	}

	void demonstrate(int size)
	{
		if (size < 10)
			size = 10; // secventa de union de mai jos foloseste nodurile 0..9

		// 1) MAKE_SET pentru 10 multimi
		cout << "=== MAKE_SET x " << size << " ===\n";
		Node** nodes = new Node*[size];
		for (int i = 0; i < size; i++) {
			nodes[i] = new Node;
			nodes[i]->key = i;
			makeSet(nodes[i]);
		}
		printSets(nodes, size);

		// 2) secventa UNION + FIND_SET
		// {x, y, nodul pe care facem FIND_SET dupa union}
		const int seq[][3] = {
			{0, 1, 0},
			{2, 1, 2},
			{6, 5, 6},
			{2, 0, 2}, // deja in aceeasi multime => nu se schimba nimic
			{6, 7, 7},
			{1, 5, 1}  // reuneste {0,1,2} cu {5,6,7}
		};
		cout << "=== UNION + FIND_SET ===\n";
		for (const auto& s : seq) {
			unionSets(nodes[s[0]], nodes[s[1]]);
			cout << "Union " << s[0] << " + " << s[1] << "; FindSet(" << s[2] << "): "
				<< findSet(nodes[s[2]])->key << "\n";
			printSets(nodes, size);
		}

		for (int i = 0; i < size; i++)
			delete nodes[i];
		delete[] nodes;

		// 3) Kruskal pe un graf cu 5 noduri si 9 muchii (ponderi mici pt lizibilitate)
		cout << "=== KRUSKAL\n";
		Graph* g = createRandomGraph(5, 9, 10);
		cout << "Graph edges:\n";
		for (int i = 0; i < g->nrEdges; i++)
			printEdge(g->edges[i]);

		int mstSize = 0;
		Edge* mst = kruskal(g, &mstSize);

		cout << "\nEdges chosen by Kruskal alg:\n";
		int total = 0;
		for (int i = 0; i < mstSize; i++) {
			printEdge(&mst[i]);
			total += mst[i].price;
		}
		cout << "Total weight: " << total << "\n";

		delete[] mst;
		freeGraph(g);
	}

	void performance(Profiler& profiler)
	{
		profiler.reset("Valori operatii");

		for (int size = STEP_SIZE; size <= MAX_SIZE; size += STEP_SIZE) {
			cout << "size actual: " << size << '\n';

			for (int test = 0; test < TEST; test++) {
				auto opMake = profiler.createOperation("opMake", size);
				auto opFind = profiler.createOperation("opFind", size);
				auto opUnion = profiler.createOperation("opUnion", size);

				// graful se construieste in afara numararii (size noduri, 4 * size muchii)
				Graph* graph = createGraph(size, 4 * size);

				int mstSize = 0;
				Edge* mst = kruskal(graph, &mstSize, &opFind, &opUnion, &opMake);

				delete[] mst;
				freeGraph(graph);
			}
		}

		// media pe cele TEST rulari
		profiler.divideValues("opMake", TEST);
		profiler.divideValues("opFind", TEST);
		profiler.divideValues("opUnion", TEST);

		// cerinta - un grafic cu 3 serii
		profiler.createGroup("allOps", "opMake", "opFind", "opUnion");

		// raportul este afisat de profiler.showReport() din main.cpp
	}


	TEST_CASE("Disjoint Sets Operations")
	{
		SECTION("MAKE_SET") {
			Node a;
			a.key = 1;
			makeSet(&a);
			REQUIRE(a.parent == &a);
			REQUIRE(a.rank == 0);
			REQUIRE(findSet(&a) == &a);
		}

		SECTION("FIND_SET") {
			Node n[4];
			for (int i = 0; i < 4; i++) {
				n[i].key = i;
				makeSet(&n[i]);
			}
			// lant construit manual: 3 -> 2 -> 1 -> 0
			n[3].parent = &n[2];
			n[2].parent = &n[1];
			n[1].parent = &n[0];
			n[0].rank = 3;

			REQUIRE(findSet(&n[3]) == &n[0]);
			// path compression: toate nodurile de pe drum pointeaza acum la radacina
			REQUIRE(n[3].parent == &n[0]);
			REQUIRE(n[2].parent == &n[0]);
			REQUIRE(n[1].parent == &n[0]);
			REQUIRE(n[0].rank == 3); // rank-ul nu se modifica
		}

		SECTION("UNION") {
			Node n[4];
			for (int i = 0; i < 4; i++) {
				n[i].key = i;
				makeSet(&n[i]);
			}
			unionSets(&n[0], &n[1]);
			REQUIRE(findSet(&n[0]) == findSet(&n[1]));
			REQUIRE(findSet(&n[0])->rank == 1); // rank-uri egale => creste cu 1
			REQUIRE(findSet(&n[2]) != findSet(&n[0]));

			// rank 0 cu rank 1 => arborele mic se leaga sub cel mare, rank-ul ramane 1
			unionSets(&n[2], &n[0]);
			Node* r = findSet(&n[0]);
			REQUIRE(findSet(&n[2]) == r);
			REQUIRE(r->rank == 1);
			REQUIRE(n[3].parent == &n[3]); // neatins
		}

		SECTION("KRUSKAL") {
			// graf fix: MST = (0,1,1) + (1,2,2) + (2,3,4) => cost 7
			Graph* g = allocGraph(4, 5);
			addEdge(g, 0, 1, 1);
			addEdge(g, 1, 2, 2);
			addEdge(g, 0, 2, 3);
			addEdge(g, 2, 3, 4);
			addEdge(g, 1, 3, 5);

			int mstSize = 0;
			Edge* mst = kruskal(g, &mstSize);
			int total = 0;
			for (int i = 0; i < mstSize; i++)
				total += mst[i].price;

			REQUIRE(mstSize == 3);
			REQUIRE(total == 7);
			delete[] mst;
			freeGraph(g);

			// graf aleator: e conex => MST are exact n - 1 muchii
			Graph* rg = createGraph(50, 200);
			REQUIRE(rg->nrEdges == 200);
			Edge* rmst = kruskal(rg, &mstSize);
			REQUIRE(mstSize == 49);

			// muchiile alese de Kruskal sunt in ordine crescatoare a ponderilor (IsSorted din Profiler.h)
			vector<int> prices(mstSize);
			for (int i = 0; i < mstSize; i++)
				prices[i] = rmst[i].price;
			REQUIRE(IsSorted(prices.data(), mstSize));
			delete[] rmst;
			freeGraph(rg);
		}
	}

} // namespace lab08
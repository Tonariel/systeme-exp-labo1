////////////////////////////////////////////////////////////////
// devoir3.cpp
// Créé par: Sara Séguin
// Date: 16 novembre 2026
// CE FICHIER N'EST PAS EXHAUSTIF, IL DONNE SIMPLEMENT DES EXEMPLES ET UNE CERTAINE STRUCTURE.À Vous de modifier.
////////////////////////////////////////////////////////////////

#include <iostream>
#include <stdlib.h>
#include <stdio.h>
#include <sstream>
#include <vector>
#include <bitset>
#include <fstream>
#include <string>

#define PAGE_t 256 // Taille d'une page (256 bytes)

////////////////////////////////////////////////////////////////
// Cette fonction retourne la valeur du byte signé
// Créé par:
// Date:
// Modifié par:
// Description:
////////////////////////////////////////////////////////////////
int fct_SignedByte(int page, int offset)
{
	// Ouvrir le fichier binaire
	std::ifstream simuleDisque("simuleDisque.bin", std::ios::binary);
	unsigned int LENGTH = 1; // Le byte signé a une longueur de 1 byte

	simuleDisque.seekg(page * PAGE_t + offset); // Trouver l'endroit correspondant au byte signé dans le fichier
	char fileRead;
	simuleDisque.read(&fileRead, LENGTH); // Lire cet emplacement
	int valeur = static_cast<signed char>(fileRead);

	// Fermer le fichier
	simuleDisque.close();

	// Retourner la valeur du byte signé
	return valeur;
}

////////////////////////////////////////////////////////////////
// Cette fonction créé un masque afin de lire les bits nécessaires. NE PAS MODIFIER ET UTILISER TEL QUEL DANS LE MAIN
// Créé par: Sara Séguin
// Modifié par:
// Description:
////////////////////////////////////////////////////////////////
unsigned createMask(unsigned a, unsigned b)
{
	unsigned r = 0;
	for (unsigned i = a; i <= b; i++)
	{
		r |= 1 << i;
	}
	return r;
}

//////////////////////
//////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////
// PROGRAMME PRINCIPAL
//////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////
int main()
{
	// Initialisation et déclarations
	int memPhysique[65536] = {0};	 // Mémoire physique
	int adressePhysique[1000] = {0}; // Adresses Physiques
	int tablePage[256][2] = {0};	 // Table de page
	int TLB[16][2] = {0};			 // TLB (cache)
	int TLB_LRU[16];				 // Talbeau pour le LRU du TLB
	int TLB_Used = 0;				 // Nombre de fois que le TLB à été utilisé
	int TLB_Unused = 0;				 // Nombre de fois que le TLB n'a pas été utilisé
	int pageFault = 0;				 // Nombre de Page Fault
	int LRU = 0;					 // Compteur pour le LRU
	std::vector<int> adresseLogique; // Adresses Logiques
	int frame = 0;

	// Lire le fichier d'adresses à traduire
	std::ifstream addresses("addresses.txt");

	std::string ligne; // Variable pour stocker chaque ligne du fichier
	while (std::getline(addresses, ligne))
	{
		adresseLogique.push_back(std::stoi(ligne)); // Convertir la ligne en entier et l'ajouter au vecteur
	}
	addresses.close();

	// Traduire l'adresse logique en adresse physique
	// 1. Traduire l'entier en bits

	// Stocker les nombres binaires dans un vecteur
	std::vector<int> bits_offset, bits_page; // Un vecteur pour les bits de page et un autre pour les bits d'offset

	// Crééer un masque pour lire juste les bits 0 à 7 (offset)
	unsigned r = 0;
	r = createMask(0, 7);

	// Créer un masque pour lire juste les bits 8 à 15 (page)
	unsigned r2 = 0;
	r2 = createMask(8, 15);

	// Initialise le TLB et le LRU
	for (int i = 0; i < 16; i++)
	{
		TLB[i][0] = -1;
		TLB[i][1] = -1;
		TLB_LRU[i] = -1;
	}

	std::ofstream sortie("sortie.txt");

	for (int i = 0; i < adresseLogique.size(); i++)
	{
		std::bitset<16> A = adresseLogique[i]; // Convertir l'adresse logique en bits

		std::bitset<8> offset(A.to_ulong() & r);	   // Lire les bits 0 à 7 (offset)
		std::bitset<8> page((A.to_ulong() & r2) >> 8); // Lire les bits 8 à 15 (page)

		// Vecteurs de page et d'offset
		bits_page.push_back(std::stoi(page.to_string(), nullptr, 2));	  // Convertir les bits en entier et les ajouter au vecteur
		bits_offset.push_back(std::stoi(offset.to_string(), nullptr, 2)); // Convertir les bits en entier et les ajouter au vecteur

		int currentPage = bits_page[i];

		int frameTLB = -1; // Initialise le frame à -1 pour indiquer qu'il n'a pas été trouvé dans le TLB

		// Vérifier si la page est dans le TLB
		for (int j = 0; j < 16; j++)
		{
			if (TLB[j][0] == currentPage)
			{
				frameTLB = TLB[j][1]; // Récupérer le frame correspondant à la page dans le TLB

				TLB_Used++;			// Incrémenter le compteur de TLB utilisé
				TLB_LRU[j] = ++LRU; // Mettre à jour le compteur LRU pour cette élément du TLB

				break;
			}
		}

		// Si la page n'est pas dans le TLB, vérifier la table de page
		if (frameTLB == -1)
		{
			TLB_Unused++; // Incrémenter le compteur de TLB non utilisé

			// Vérifier si la page est dans la table de page
			if (tablePage[currentPage][1] != 1)
			{
				pageFault++; // Incrémenter le compteur de page fault

				std::cout << "Page non-chargée dans la table" << std::endl;

				// Charger la page depuis le disque
				std::ifstream simuleDisque("simuleDisque.bin", std::ios::binary);

				simuleDisque.seekg(currentPage * PAGE_t);

				char fileRead[PAGE_t];

				simuleDisque.read(fileRead, PAGE_t); // Lire cet emplacement

				for (int j = 0; j < PAGE_t; j++)
				{
					memPhysique[j + (frame * PAGE_t)] = static_cast<signed char>(fileRead[j]); // Stock la page dans la mémoire physique
				}

				// Fermer le fichier
				simuleDisque.close();

				tablePage[currentPage][1] = 1;		 // Marque la page comme chargée dans la table de page
				tablePage[currentPage][0] = frame++; // Met le frame correspondant à la page dans la table de page
			}

			frameTLB = tablePage[currentPage][0];

			int positionTLB = -1;

			// Vérifier si le TLB a de la place pour une nouvelle entrée
			for (int j = 0; j < 16; j++)
			{
				if (TLB[j][0] == -1)
				{
					positionTLB = j;
					break;
				}
			}

			// Si le TLB est plein, trouver la position de l'entrée la moins récemment utilisée (LRU)
			if (positionTLB == -1)
			{
				int tempsMinimum = TLB_LRU[0];
				positionTLB = 0;

				for (int j = 1; j < 16; j++)
				{
					if (TLB_LRU[j] < tempsMinimum)
					{
						tempsMinimum = TLB_LRU[j];
						positionTLB = j;
					}
				}
			}

			TLB[positionTLB][0] = currentPage; // Mettre la page dans le TLB
			TLB[positionTLB][1] = frameTLB;	   // Mettre le frame correspondant à la page dans le TLB
			TLB_LRU[positionTLB] = ++LRU;	   // Mettre à jour le compteur LRU pour cette élément du TLB
		}

		adressePhysique[i] = (frameTLB * PAGE_t) + bits_offset[i]; // Calculer l'adresse physique en combinant le frame et l'offset

		sortie << "Virtuelle : " << adresseLogique[i]
			   << " Physique : " << adressePhysique[i]
			   << " Valeur décimale : " << memPhysique[adressePhysique[i]]
			   << " Valeur binaire : " << std::bitset<8>(memPhysique[adressePhysique[i]])
			   << std::endl;
	}

	std::cout << "TLB : " << TLB_Used << "( " << (static_cast<double>(TLB_Used) / adresseLogique.size()) * 100 << "% )"
			  << " Page Fault : " << pageFault << "( " << (static_cast<double>(pageFault) / adresseLogique.size()) * 100 << "% )"
			  << " TLB missed : " << TLB_Unused
			  << std::endl;

	sortie << "TLB : " << TLB_Used << "( " << (static_cast<double>(TLB_Used) / adresseLogique.size()) * 100 << "% )"
		   << " Page Fault : " << pageFault << "( " << (static_cast<double>(pageFault) / adresseLogique.size()) * 100 << "% )"
		   << " TLB missed : " << TLB_Unused
		   << std::endl;
	sortie.close();

	return 0;
}

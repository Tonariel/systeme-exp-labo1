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
	std::vector<int> adresseLogique; // Adresses Logiques
	int frame = 0;

	// Lire le fichier d'adresses à traduire
	std::ifstream addresses("addresses.txt");

	std::string ligne;
	while (std::getline(addresses, ligne))
	{
		adresseLogique.push_back(std::stoi(ligne));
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

	// Boucler sur les 1000 adresses
	for (int i = 0; i < adresseLogique.size(); i++)
	{
		std::bitset<16> A = adresseLogique[i];

		std::bitset<8> offset(A.to_ulong() & r);
		std::bitset<8> page((A.to_ulong() & r2) >> 8);

		// Vecteurs de page et d'offset
		bits_page.push_back(std::stoi(page.to_string(), nullptr, 2));
		bits_offset.push_back(std::stoi(offset.to_string(), nullptr, 2));
	}

	// Table de pages
	// Une adresse à la fois, vérifier si elle est dans la table de page

	for (int i = 0; i < bits_page.size(); i++)
	{
		if (tablePage[bits_page[i]][1] != 1)
		{
			std::cout << "Page non-chargée dans la table" << std::endl;
			// Charger la page
			std::ifstream simuleDisque("simuleDisque.bin", std::ios::binary);

			simuleDisque.seekg(bits_page[i] * PAGE_t);
			char fileRead[PAGE_t];
			simuleDisque.read(fileRead, PAGE_t); // Lire cet emplacement

			for (int j = 0; j < PAGE_t; j++)
			{
				memPhysique[j + (frame * PAGE_t)] = static_cast<signed char>(fileRead[j]);
			}

			// Fermer le fichier
			simuleDisque.close();

			tablePage[bits_page[i]][1] = 1;
			tablePage[bits_page[i]][0] = frame++;
		}
	}

	// Calcul de l'adresse physique
	for (int i = 0; i < bits_page.size(); i++)
	{
		int frame = tablePage[bits_page[i]][0];

		adressePhysique[i] = (frame * PAGE_t) + bits_offset[i];
		std::cout << "Virtual address: " << adresseLogique[i] << " Physical address: " << adressePhysique[i] << " Value: " << memPhysique[(frame * PAGE_t) + bits_offset[i]] << std::endl;
	}

	return 0;
}
